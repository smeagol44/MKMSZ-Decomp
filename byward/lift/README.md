# Lifter

`lift.py` turns matching C for the N64 into host C that runs on a
[machine](../include/byward/machine.h) in place of the interpreter. It reads
the sources and never edits them. The output, `lifted.c`, exists only in a
build tree and defines the `lift_module` that a game names in its
`MachineHost`.

```sh
python3 byward/lift/lift.py TREE RULES OUT [--report FILE]
```

TREE is a matching decompilation: `src/n64/` with GCC 2.7.2 or IDO sources and
headers, and `config/` with `functions.tsv` (address, scope, unit and status of
each function), `symbols.ld`, one `overlay_*.ld` per overlay and optionally
`lift_holds.tsv` and `ido_bss.tsv`. RULES is the game's folder of facts that no
source shows. In CMake, `byward_lift(<target> TREE ... RULES ...)` runs the
lifter and builds the library.

| File in RULES | Contents |
|---|---|
| `game.tsv` | `bank`: the number that `Machine.bank` has while an overlay is loaded. `switches`: the range of the routines that switch threads |
| `pauses.tsv` | instructions where a step can end inside a function |
| `leftovers.tsv` | [words that nobody set](#words-that-nobody-set) |
| `layouts.tsv`, `held.tsv` | [exact layouts](#exact-layouts) and the functions that must do without |
| `assembly.tsv`, `assembly/` | C equivalents of routines that were never C |

[Absolute Zero's rules](../../absolute-zero/lift/README.md) are the example,
with the programs that derive the long tables from an image.

## How lifted code behaves

Lifted code keeps the original program's memory and calling convention, so
lifted and interpreted functions can call each other freely.

- **Memory.** Every object keeps its O32 layout and its guest address.
  Pointers are 32-bit guest words. Loads and stores use the machine's checked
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
- **Threads.** A function that may switch threads (it reaches the
  switch routines that `game.tsv` names, directly, through a callee or through an
  unknown pointer) is marked `waits`. It binds only when each guest thread
  has a [host stack](../include/byward/context.h). The guest's 12-word record stays
  the authority on what runs next. Its stack resumes only if the record is
  still exactly what that stack left there. A record that the game rewrote
  starts again at its own entry.
- **Pauses.** `pauses.tsv` lists the points where the game's frame loop
  hands the step back to the host. An empty loop on memory that no table row
  explains fails instead of hanging.

## Words that nobody set

Some originals read a register or stack word before writing it. The value
is whatever the compiler, a caller or an earlier thread left there. Host C
would read an undefined local, so each case needs a rule in
`leftovers.tsv`:

| Place | Meaning |
|---|---|
| `$17` | the variable lives in this register and starts with its value |
| `sp-52` | it lives in this stack word, below the stack pointer at entry; `sp-32:4` if only four bytes matter |
| `>$16`, `>sp-40` | later code reads the variable in this register or stack word, so write it there. With `-` for the variable, `value` is a constant that the original keeps in the register |
| `asm` | the source's own `asm` output names the register |
| `dead` | no path uses the value |

With `return` for the variable, the row says what the original returns when
no return statement ran. `value` is that constant, and `dead` means that every
caller drops it. `gcc -O0 -Wreturn-type` on a lifted build without these rows
names every function that can end that way.

The lifter finds candidates with a flow analysis of each function. A local
that may be read unassigned and has no row gets a flag,
often only because the analysis can't see that two conditions agree. If such a
read ever happens, the original's word is unknown. [Unproven places](#unproven-places)
says what follows. Reads of a listed register are counted too, at the point
where the value is really used.

### What runs natively inside a guest thread

A game may reuse thread records without clearing them, so a new thread finds
the saved registers and stack words of the previous one. Native code there
must leave what the original would have left. A function runs natively inside
a guest thread if

- it has an exact layout (next section), and no stack word that the layout
  gives up is one that the table says a new thread reads; or
- it cannot be on the stack while the thread waits, or its original changes
  no callee-saved register, and its original writes none of the stack words
  in the table. Saving
  registers at its start is fine, because native code makes the same saves. So
  is storing an argument register in the caller's frame.

[lift.c](../execution/lift.c) decides this from the original instructions in memory, once per
function and depth, and says no when it is unsure. There is one mode. In the
table, `thread` in the `value` column marks a word that can come from another
thread. No value is ever taken from a recording.

## Exact layouts

A process can be suspended in any call. Then its saved registers are in its
thread record and its stack frame stays in memory, and both outlive it.
`layouts.tsv` says, for each function, where the original keeps
what, so that native code can keep the same words in the same places:

| Column | Meaning |
|---|---|
| `scope`, `start` | the function, by address. No row names a function. |
| `source` | fingerprint of the lowered code without its names |
| `frame` | the original's frame size, which the native frame then has too |
| `slots` | the original's offset of each native stack local. `-`: the original keeps it in registers, so native code keeps it [outside the frame](../include/byward/machine.h) |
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

### Held functions

A row in `held.tsv` takes a function's layout away. `kind`
decides whether it may still run natively:

| `kind` | Where the fault lies | Effect |
|---|---|---|
| `layout` | only in what the function leaves in saved registers and dead stack words. Its calls, arguments, memory and result are shown to be the original's | runs natively [where nothing is left for a thread](#what-runs-natively-inside-a-guest-thread) |
| anything else, or empty | in what the function does, or not known | interpreted everywhere, like a row of `config/lift_holds.tsv`: no native body exists, so neither a dispatch nor a native caller can reach one |

So a new failure denies native code until someone shows that the layout alone
is at fault. `config/lift_holds.tsv` is for open questions about the game itself,
which no comparison of the two forms can settle.

### Unproven places

Two things can bring a run to a place where nobody has shown what the original
would leave: a local that is read before anything set it, and a layout's
`? ?`. Neither has a safe value to fall back on, and the function can't be
taken back to the interpreter in the middle.

| Run | What happens |
|---|---|
| Play | It names the place once on stderr, counts it, uses zero for an unknown value and goes on |
| A run that verifies | The host reads the count from `lift_stats` and fails at the end |
| `BYWARD_LIFT_VERIFY=strict`, `BYWARD_LIFT_UNPROVEN=stop` | The run ends at the place |

What play risks by going on: a later thread that reuses the record may read
one wrong saved register or stack word, in a place where the original reads
what an earlier thread left. The words that are known to be read that way are
in `leftovers.tsv`. Everything else that the place computes is compared C.

## Hand-written assembly

A row of `assembly.tsv` binds C from `assembly/` to the address of a routine
that was hand-written in the original. It is lifted, bound and compared like
recovered functions, and earns no matching credit. 64-bit division in
recovered C goes through `lift_udiv64` and its relatives in
[lift.h](../include/byward/lift.h), which repeat a trait of the library's own
routine: it is short by one for an exact power-of-two multiple of a divisor
above 2^32.

## What stays on the interpreter

`lift-report.tsv` in the build tree gives every function's result. The lifter
declines what it can't lower faithfully, such as a variadic function, one that
returns a structure or a static local that it can't place. It writes no native
body for a function that `lift_holds.tsv` or `held.tsv` withholds, so neither
a dispatch nor another native function can reach one. Original code without
recovered C is also interpreted.

At run time `lift_bind` takes a function only if no hook that applies to its
bank lies inside its range. A host service at its first instruction keeps the
first say, and the lifted code runs when the service declines. The table holds
all banks and never changes. `Machine.bank` selects the entry on every
dispatch, including when two overlays have functions at the same address.
Calls from other lifted code check the same state and fall back to the
interpreter.

## Controls

| Variable | Effect |
|---|---|
| `BYWARD_LIFT=off` | Bind nothing. Every function is interpreted. |
| `BYWARD_THREADS=off` | Interpret the original context switches. Functions that wait are then interpreted too. |
| `BYWARD_LIFT_UNPROVEN=stop` | End the run at the first [unproven place](#unproven-places). The default is to say so and go on. |
| `BYWARD_LIFT_EXCLUDE=a,b` | Keep the named functions interpreted (for bisecting). |
| `BYWARD_LIFT_VERIFY=1` | Compare lifted calls with the original instructions (below). |
| `BYWARD_LIFT_VERIFY=strict` | As above, and stop at the first difference. |

CMake option `BYWARD_LIFT` is `AUTO` (lift when `pycparser` and a GCC or
Clang driver are available), `ON` (require them) or `OFF` (empty table, no
Python needed). Install the parser with
`python3 -m pip install -r byward/lift/requirements.txt`. With clang-cl the
build preprocesses with the `clang` next to it; GCC and Clang preprocessing
produce identical output.

## Comparison mode

With `BYWARD_LIFT_VERIFY`, every outermost lifted call runs twice. The native run executes with a byte journal. Its writes are
undone and the host's own state is restored. Then the same call runs on the
original instructions with all lifted code disabled, and that result is kept.
The two runs must agree on:

- every byte either run wrote, except native locals [outside the frame](../include/byward/machine.h)
  and the dead stack between the lowest
  stack pointer seen on the caller's stack and the entry stack pointer, and
  the part of the private stack of `machine_call_aside` that they used (tracked
  separately, so it never widens the first exclusion);
- the return registers for the function's return type, `$s0`–`$s7`,
  `$f20`–`$f31`, `$sp` and `$fp`;
- the host state that the game gave to `machine_open`, and the number and
  every word of the effects reported with `machine_effect`.

Native callees inside a compared call are covered by the same comparison.
A call that reaches a thread switch cannot run twice. The attempt is undone,
the function runs once natively, and its callees are compared one by one.
Registers saved in a thread record are not compared, because they belong to
the frame that saved them.


Two machines side by side cover what a single one can't. They share nothing,
so a game can run one with `BYWARD_LIFT=off` and `BYWARD_THREADS=off`, the
other natively, and compare memory after each step.
[Absolute Zero's lockstep](../../absolute-zero/lift/README.md#paired-machines)
does that.

## Tests

`byward_lift` lifts the synthetic sources in
[lift_fixture](../tests/lift_fixture/) and checks layout, bit fields,
conversions, shifts, frames, helpers, copies, traps, a binding beyond index 32
and bank gating. It also covers threads on host stacks (switch, restart,
reuse of a record, a switch to itself, an interpreted partner, an error
below another stack), an exact layout, what stays interpreted without one, a
held function, pauses, leftover words, wide division, evaluation order and
label tables. It runs the real interpreter on hand-written original
instructions as negative controls: an extra non-stack write, a changed effect
and a write between the private stack and the caller's are each reported. A
write below the stack pointer is not.

## Extending

Prefer changes to the lifter over hand-written replacements. When a function
is rejected, its report line names the construct. Add support only with a
fixture case, and with clean comparison runs of every game that uses the
lifter. Never edit matching C to make it liftable.
