# Lifted recovered C

`lift.py` turns the matching N64 C under `src/n64` into host C that runs
inside the campaign stage machine (`native/temple`) in place of the
interpreter. It reads the sources and never edits them. The output,
`lifted.c`, exists only in the build tree.

[Prometheus I](../../docs/campaigns/prometheus/prometheus1.md) introduced it.
[Aurora V](../../docs/campaigns/aurora/aurora5.md) extends it across the
campaign and measures an independent workload.
[Prometheus II](../../docs/campaigns/prometheus/prometheus2.md) runs the
guest's threads on host stacks, which admits every function that waits.
[Prometheus III](../../docs/campaigns/prometheus/prometheus3.md) keeps the
original's registers and stack frames, so that process bodies run natively too.

## How lifted code behaves

Lifted code keeps the original program's memory and calling convention, so
lifted and interpreted functions can call each other freely.

- **Memory.** Every object keeps its O32 layout and its guest address.
  Pointers are 32-bit guest words. Loads and stores use the stage's checked
  big-endian accessors (`word_at`, `put32`, …), so an invalid address stops
  the run exactly as it does in the interpreter.
- **Layout.** The lifter computes O32 sizes, alignment (eight for doubles and
  64-bit integers), unions and big-endian bit fields itself. `sizeof` is
  always the target size. A layout assertion in the source
  (`typedef char check[cond ? 1 : -1]`) that fails under this model rejects
  the whole unit.
- **Locals.** Scalar locals whose address is never taken are host variables.
  Arrays, structures and address-taken locals live in a frame below the guest
  stack pointer, and the stack pointer is lowered for the duration of the
  call, as it is in the original.
- **Calls.** A lifted callee that is live is called directly. Anything else
  (an interpreted function, an assembly routine, a function pointer) is
  entered through `lift_call` with O32 argument registers, stack arguments,
  `$f12`/`$f14` and the return sentinel, and the interpreter runs it.
  Unit-local helpers with no entry of their own (inlined by GCC) run only
  inside their callers.
- **Arithmetic.** Integer types map to fixed-width host types. Generated
  code is compiled with wrapping signed arithmetic and without float
  contraction. Variable shift counts use the low five bits, like `sllv`.
  Division by zero and the one overflowing quotient stop the run, like
  GCC's `break 7` and `break 6`. Float to integer conversions stop outside
  the range `trunc.w` accepts, as the interpreter does. Unsigned to float
  conversions go through double, as GCC 2.7.2 expands them. Plain `char` is
  signed for GCC units and unsigned for IDO units.
- **Order.** Calls inside an expression are evaluated first, left to right,
  before the rest of the expression; a call on the right of an assignment
  runs before the destination address is computed (GCC's `preexpand_calls`
  and `expand_assignment`). Operands and arguments with side effects are
  evaluated from left to right, as GCC 2.7.2 does.
- **Threads.** A function that may switch threads (it reaches the context
  assembly at `8007CA64`–`8007CBD0`, directly, through a callee or through an
  unknown pointer) is marked `waits`. It binds only when each guest thread
  has a [host stack](../temple/context.h). The guest's 12-word record stays
  the authority on what runs next. Its stack resumes only if the record is
  still exactly what that stack left there. A record that the game rewrote
  starts again at its own entry.
- **Pauses.** [pauses.tsv](pauses.tsv) lists the points where the frame loop
  hands the step back to the host. An empty loop on memory that no table row
  explains fails instead of hanging.

## Words that nobody set

Some originals read a register or stack word before writing it. The value
is whatever the compiler, a caller or an earlier thread left there. Host C
would read an undefined local, so each case needs a rule in
[leftovers.tsv](leftovers.tsv):

| Place | Meaning |
|---|---|
| `$17` | the variable lives in this register and starts with its value |
| `sp-52` | it lives in this stack word, below the stack pointer at entry; `sp-32:4` if only four bytes matter |
| `>$16`, `>sp-40` | later code reads the variable in this register or stack word, so write it there. With `-` for the variable, `value` is a constant that the original keeps in the register |
| `asm` | the source's own `asm` output names the register |
| `dead` | no path uses the value |

With `return` for the variable, the row says what the original returns when
no return statement ran. `value` is that constant, and `dead` means that every
caller drops it. Three functions can end that way. Two of them pass on the
constant of their last comparison, and their callers act on it. The list is
complete: `gcc -O0 -Wreturn-type` on a lifted build without these rows names
exactly these three.

The lifter finds candidates with a flow analysis of each function. A local
that may be read unassigned and has no row gets a flag. 43 functions have
one, most because the analysis can't see that two conditions agree. If such a
read ever happens, the original's word is unknown. [Unproven places](#unproven-places)
says what follows. No run so far has had one. Reads of a listed register are counted too, at the point
where the value is really used.

### What runs natively inside a guest thread

The game reuses thread records without clearing them, so a new thread finds
the saved registers and stack words of the previous one. Native code there
must leave what the original would have left. A function runs natively inside
a guest thread if

- it has an exact layout (next section), and no stack word that the layout
  gives up is one that the table says a new thread reads; or
- it cannot be on the stack while the thread waits, or its original changes
  no callee-saved register, and its original writes none of the stack words
  in the table, all within 176 bytes of the end of a thread's stack. Saving
  registers at its start is fine, because native code makes the same saves. So
  is storing an argument register in the caller's frame, as `__sinf` does.

`lift.c` decides this from the original instructions in memory, once per
function and depth, and says no when it is unsure. There is one mode. In the
table, `thread` in the `value` column marks a word that can come from another
thread. No value is ever taken from a recording.

## Exact layouts

A process can be suspended in any call. Then its saved registers are in its
thread record and its stack frame stays in memory, and both outlive it.
[layouts.tsv](layouts.tsv) says, for each function, where the original keeps
what, so that native code can keep the same words in the same places:

| Column | Meaning |
|---|---|
| `scope`, `start` | the function, by address. No row names a function. |
| `source` | fingerprint of the lowered code without its names |
| `frame` | the original's frame size, which the native frame then has too |
| `slots` | the original's offset of each native stack local. `-`: the original keeps it in registers, so native code keeps it [outside the frame](../temple/machine.h) |
| `saves` | register@offset: what the original saves on entry. `?` marks a save that only some paths make |
| `calls` | point=address: where each call returns to |
| `rules` | point, target, value: at this point of the native code, set this register or stack word |
| `loose` | stack words that native code does not keep |

A point is a place in the lowered code: `x3` the fourth write of a local, `c1`
the second call's result, `b1` just before that call, `l`, `a` and `v` a load,
an address and another value, `s4` the start of a statement, `p0` a parameter,
`e` the entry, and `b3/x0` the first write in the helper inlined at the fourth
call. A value names points, locals (`y0`), registers as they are now (`$17`),
frame addresses (`sp+24`), constants (`#1F`) or an operation on them
(`add($17,#8)`). `x6?y3=5 $18 #1` applies only if local 3 holds 5, `b4?y3 $18 y3` only once local 3 has a value,
and `b4?x4@x6 $18 #0` only if the write `x4` came after the write `x6`.

Renaming anything in the source changes no fingerprint. A real change to the
function, or to how the lifter lowers it, does. The build then names the
function and leaves it without a layout, which is slower and still exact.

### Where the rows come from

[derive/derive.py](derive/derive.py) makes the table from the owner's image:

```sh
python3 native/lift/derive/derive.py "$ROM" /tmp/layouts --build build/aurora-linux-gcc
python3 native/lift/derive/derive.py "$ROM" /tmp/layouts --build build/aurora-linux-gcc --check 7
```

It runs the original instructions of every function beside a native build
that reports each point, on generated state ([generate.c](derive/generate.c))
and during play ([play.c](derive/play.c)). [infer.py](derive/infer.py) looks
for rules under which every register and stack word agrees at every call. It
learns from one seed's runs, replays the rules on the runs of four more seeds
and of the play, adds the runs that refute them, and learns again until no run
does. Where that gives a row, the function runs once more with its locals in
the original's places. Code that reads a stack word which nobody set takes the
original's path only then. The rows state relations that hold for all runs.
They contain no recorded game values.

No rule covers what the original writes to its frame through a pointer, as into
an array. There the derivation compares the frame itself with the native slots.
A word that differs, or that no slot holds, becomes `loose`, so the function is
interpreted wherever a later thread reads that word.

A local that [leftovers.tsv](leftovers.tsv) puts in the original's own place needs no
rule: native code writes that word itself, and a rule would write it twice.
The build names such a row and leaves the function without a layout.

A call is not compared if nothing can show the difference: a callee that has
no frame, touches no saved register and calls nothing hides what those
registers hold meanwhile.

That is evidence and not a proof. Four things limit what can go wrong:

- A function whose rules miss anything gets no row.
- A rule prefers values that must exist where it applies. A value from a
  branch that may be skipped is a last resort.
- A place that no log reached carries the rule `? ?`. When play gets there
  inside a guest thread, it is an [unproven place](#unproven-places).
- `--check` compares every row on state from another seed, and `lockstep`
  compares whole routes. `--refine 101-110` checks ten seeds one after the
  other and learns every row that fails again, with the runs that refuted it.
  A function that keeps failing is [held](#held-functions) until a change
  explains the difference.

`--results SEED` leaves the rows out and compares what each function does. The
functions it still names were opened one by one. None is a fault in the
native code:

| Cause in the generated state or the comparison | Functions |
|---|---|
| Native code divides 64-bit numbers in place and doesn't call the division routine | `__ull_rem`, `__ull_div`, `__ll_rem`, `__ll_div`, `__ull_divremi`, `__ll_mod`, `func_800980A0`, `func_80098150`, `func_80098210`, `wess_compute_track_step` |
| The host serves the call in play, or pauses there | `return_to_title_menu`, `game_frame_loop` |
| The function calls itself, or an invented pointer makes it do so, and the generator ends the native run there | `animation_advance`, `bridge_boss_choose_attack`, `alResampleParam` |
| An invented pointer is odd. The original reads one byte of the halfword that C reads | `combo_run` |
| It reads a stack word that nobody set, and here the two frames differ. Rows give such a word the original's place | `options_controller_page`, `menu_cursor_process` |
| An invented size or index runs past a local buffer | `note_manager_run`, `note_draw_list`, `save_draw_list` |
| An invented result is not what the callee can return | `test_arena_create_opponent` |
| Objects overlap, and the compilers order their accesses differently | `draw_emit_textured_quad`, `draw_emit_untextured_quad`, `draw_emit_texture_rect`, `pickup_manager`, `audio_build_task`, `encounter_pose_step_forward` |
| A stack address is used as a number | `special_polar_blast`, `water_draw_spiral` |
| The result is a NaN, and only its payload differs | `_doModFunc` |

[paired.py](derive/paired.py) runs `lockstep` on 97 routes at once, or on more
generated ones with `--seeds`. With `--culprits` it replays each difference and
names the function that owns the word. The summary also lists every recovered
function that the interpreter had to run in the native machine.

### Held functions

A row in [held.tsv](derive/held.tsv) takes a function's layout away. `kind`
decides whether it may still run natively:

| `kind` | Where the fault lies | Effect |
|---|---|---|
| `layout` | only in what the function leaves in saved registers and dead stack words. `derive.py --results` finds the same calls, arguments, memory and result as the original's | runs natively [where nothing is left for a thread](#what-runs-natively-inside-a-guest-thread) |
| anything else, or empty | in what the function does, or not known | interpreted everywhere, like a row of [lift_holds.tsv](../../config/lift_holds.tsv): no native body exists, so neither a dispatch nor a native caller can reach one |

So a new failure denies native code until someone shows that the layout alone
is at fault. `lift_holds.tsv` is for open questions about the game itself,
which no comparison of the two forms can settle.

### Unproven places

Two things can bring a run to a place where nobody has shown what the original
would leave: a local that is read before anything set it, and a layout's
`? ?`. Neither has a safe value to fall back on, and the function can't be
taken back to the interpreter in the middle.

| Run | What happens |
|---|---|
| Play | It names the place once on stderr, counts it, uses zero for an unknown value and goes on |
| `--replay`, `--verify` and `--tour` of the campaign and of Temple | The run goes on to its end and then fails |
| `lockstep`, `AURORA_LIFT_VERIFY=strict`, `AURORA_LIFT_UNPROVEN=stop` | The run ends at the place |

What play risks by going on: a later thread that reuses the record may read
one wrong saved register or stack word, in a place where the original reads
what an earlier thread left. The words that are known to be read that way are
in `leftovers.tsv`. Everything else that the place computes is compared C.

## Hand-written assembly

[assembly.tsv](assembly.tsv) binds C equivalents of routines that were never
C: `sqrtf` and the four 64-bit division entries. They are lifted, bound and
compared like recovered functions and earn no matching credit. The original
division is short by one for an exact power-of-two multiple of a divisor
above 2^32. `lift_udiv64` repeats that, and every 64-bit division in recovered
C goes through it, because the original calls the same routine.
`lift_compare "$ROM" --assembly` compares them over two million operands.

## What stays on the interpreter

The report (`lift-report.tsv` in the build tree) gives every function's
result. At present 14 of 2,374 are not lifted: two WESS functions with a
static local the lifter can't place, four that return a structure, one
variadic function, one that passes too few arguments, three controller probes
that read words the table has no place for, and three that
[lift_holds.tsv](../../config/lift_holds.tsv) names. Exact bytes do not settle
an open runtime question, so a held function keeps its original instructions
and their memory layout. It has no native body, so neither a dispatch nor
another native function can reach one. Original code without recovered C is
also interpreted.

At run time the stage binds a lifted function only if no hook that applies
to its overlay lies inside its range. A host service at its first
instruction keeps the first say, and the lifted code runs when the service
declines. An immutable table contains all eight overlays. A PC hook requests
a lookup. The loaded file ID selects the entry on every dispatch, including
when two overlays have functions at precisely the same address. Calls
from other lifted code check the same state and fall back to the interpreter.

## Controls

| Variable | Effect |
|---|---|
| `AURORA_LIFT=off` | Bind nothing. Every function is interpreted. |
| `AURORA_THREADS=off` | Interpret the original context switches. Functions that wait are then interpreted too. |
| `AURORA_LIFT_UNPROVEN=stop` | End the run at the first [unproven place](#unproven-places). The default is to say so and go on. |
| `AURORA_LIFT_EXCLUDE=a,b` | Keep the named functions interpreted (for bisecting). |
| `AURORA_LIFT_VERIFY=1` | Compare lifted calls with the original instructions (below). |
| `AURORA_LIFT_VERIFY=strict` | As above, and stop at the first difference. |

CMake option `AURORA_LIFT` is `AUTO` (lift when `pycparser` and a GCC or
Clang driver are available), `ON` (require them) or `OFF` (empty table, no
Python needed). Install the parser with
`python3 -m pip install -r native/lift/requirements.txt`. With clang-cl the
build preprocesses with the `clang` next to it; GCC and Clang preprocessing
produce identical output.

## Comparison mode

With `AURORA_LIFT_VERIFY`, every outermost lifted call runs twice. The native run executes with a byte journal. Its writes are
undone and the stage's own state is restored. Then the same call runs on the
original instructions with all lifted code disabled, and that result is kept.
The two runs must agree on:

- every byte either run wrote, except native locals [outside the frame](../temple/machine.h)
  and the dead stack between the lowest
  stack pointer seen on the caller's stack and the entry stack pointer, and
  the part of the sound constructors' private stack that they used (tracked
  separately, so it never widens the first exclusion);
- the return registers for the function's return type, `$s0`–`$s7`,
  `$f20`–`$f31`, `$sp` and `$fp`;
- the stage state, file loads, sound random state, the host flags `live`,
  `armed`, `pad` and `in_sound`, and the number and every field of the sound
  events sent to the audio sink, including all track parameters.

Native callees inside a compared call are covered by the same comparison.
A call that reaches a thread switch cannot run twice. The attempt is undone,
the function runs once natively, and its callees are compared one by one.
Registers saved in a thread record are not compared, because they belong to
the frame that saved them.

Paired machines cover the rest. `native/tests/lockstep.c` runs the original
instructions in one machine and native code in another, with nothing passed
between them. After every step it requires:

- equal memory, except the words listed below;
- equal stage state, loaded files and sound random state;
- equal `$s0`–`$s7` and `$fp` in all 65 thread records,
  and equal stack words where new threads read leftovers;
- a partner for every read of a word that nobody set, with the same value if
  that value is used.

Not compared, because their contents belong to a compiler:

| Range | Contents |
|---|---|
| `807A0000` and up | stacks of the frame loop, host calls and sound constructors |
| `802E71F8`, 48 bytes | the scheduler's saved context |
| `800EED80` + n × `720`, bytes `8`–`628`, n < 65 | each thread's saved context and stack, apart from the words above |
| any pair of words that both point into the same thread's stack, or both into the first range | a local that the two compilers placed differently |

`--stage=N --retry=N` picks a start and `--seed=N` plays generated input.
`--oracle` passes the first machine's leftover
words to the second. That helps to find a cause and proves nothing about
play, so results with it must say so.

`native/tests/lift_compare.c` runs the Temple tape this way and prints the
counts per function. Append `--campaign` for the 37,376-step reference
route. It needs the owner's image and prints no game data.

## Tests

- `lift_fixture` (CTest, no media) lifts the synthetic sources in
  `native/tests/lift_fixture` and checks layout, bit fields, conversions,
  shifts, frames, helpers, copies, traps, a binding beyond index 32 and
  overlay gating. It also covers threads on host stacks (switch, restart,
  reuse of a record, a switch to itself, an interpreted partner, an error
  below another stack), an exact layout, what stays interpreted without one, a held
  function, pauses, leftover words, wide division, evaluation order and label tables. It runs the real
  interpreter on hand-written original instructions as negative controls:
  an extra non-stack write, a changed sound parameter and a write between
  the sound stack and the caller's stack are each reported; a write below
  the stack pointer is not.
- `machine` (CTest, no media) checks the real table: every Temple-overlay
  entry declines while the overlay is unloaded and a resident binding beyond
  index 32 runs on synthetic memory.
- The private [campaign](../README.md#campaign-private-regression) and
  [Temple](../README.md#temple-private-regression) checks.

## Extending

Prefer changes to the lifter over hand-written bridges. When a function is
rejected, its report line names the construct. Add support only with a
fixture case and clean comparison runs on both tapes. Never edit the
matching C to make it liftable.
