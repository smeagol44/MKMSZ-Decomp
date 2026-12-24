# Prometheus II — breaking free

> [Prometheus III](prometheus3.md) replaced both modes. There is one mode now, it
> is faithful, and no recorded value is left. This report stays as the record of
> what was measured then.

Aurora now runs the game's processes, its scheduler and nearly all of its
recovered functions natively. There are two modes.

- **Default, faithful.** Words that one process leaves behind for the next stay
  what the original leaves, so nothing depends on the route. The reference
  campaign interprets 411,479,914 MIPS instructions, 70% less than Aurora V.
- **`AURORA_LIFT=fast`, optional.** Nothing is interpreted: the campaign and
  the Temple route fetch 0 original instructions. In return, a few words that an
  unrelated earlier process left behind take values recorded on the reference
  campaign. A known Fire route differs because of one of them.

Both modes print Sigma VI's digest for the campaign from Temple to Prison.

## Result

| Reference campaign, 37,376 steps | Interpreter only | Aurora V | Default | Fast |
|---|---:|---:|---:|---:|
| Instruction fetches | 19,315,551,878 | 1,352,392,405 | 411,479,914 | 0 |
| Matched functions with interpreted entries | | 521 | 582 | 0 |
| Calls of matched functions that enter the interpreter | | 1,597,684 of 93,299,462 | 306,114 of 93,299,475 | 0 |
| Matched functions running as C | | 396 | 421 | 918 |
| Lifted at build, of 2,374 | | 972 | 2,333 | 2,333 |

| Temple route, 4,461 steps | Interpreter only | Aurora V | Default | Fast |
|---|---:|---:|---:|---:|
| Instruction fetches | 432,305,327 | 59,469,517 | 22,797,376 | 0 |

Measured with `tools/temple_execution.py` at 5650fda, with Omega XVII merged.
Both baselines are unchanged.

What Aurora V still interpreted, by reason:

| Reason | Functions | Fetches | Removed by |
|---|---:|---:|---|
| Reads a register or stack word nobody set | 26 | 726,354,097 | Leftover rules |
| May switch threads, or calls something that may | 444 | 350,714,808 | Threads on host stacks |
| Indirect call to an unknown target | 20 | 109,344,414 | Threads on host stacks |
| Lifted but blocked by a hook inside it | 16 | 3,087,215 | Services that decline, pauses, bridge scope |
| Evaluation order, computed `goto`, argument count | 15 | 4,968,184 | Lifter |
| Context switch assembly | | 76,706,420 | Host stacks |
| 64-bit division and `sqrtf` | | 81,191,152 | C equivalents |
| Inventory menu | | 26,115 | Recovered by Omega XVII |

The default mode gives part of the first two rows back, for the reason
[below](#words-that-nobody-set).

## Guest threads on host stacks

The original scheduler saves 12 registers in a thread record and loads
another set. Native code cannot resume from such a record, so every function
that could wait had to stay interpreted, with all its callers. That was the
largest architectural limit.

Each guest thread now owns a [host stack](../../../byward/include/byward/fiber.h):
fibers on Windows, `ucontext` elsewhere. The [context
module](../../../byward/execution/context.c) replaces the four assembly
routines. This holds for any mix of native and interpreted frames. It needs
no list of processes and knows nothing about the game except the record's
layout. Indirect calls became safe with it, because their target may now
switch. The scheduler itself is unmodified recovered C. Without host stacks,
as in a browser build, these functions fall back to the interpreter.

The frame loop never returns, so it also owns a stack and pauses at three
[listed points](../../../absolute-zero/lift/pauses.tsv) where the host presents a
frame or delivers a retrace.

### When a stack resumes

The guest's record is the only authority on what runs next. A switch writes
the same words as before and resumes a host stack only if the record still
holds the 12 words that this stack saved there. Otherwise a clean stack
starts at the record's entry. The question is whether equal words could ever
belong to another thread. These are the original events that write a record:

| Event | What it writes | Effect here |
|---|---|---|
| A new process (`controller_clone_alloc`, `actors.c`) | a function's entry as return address, a fresh stack pointer | Never equal: a suspended native stack saved a return address inside a wait, and interpreted code saved the address after its call. Starts anew |
| Restart of a process from inside it | the same, then loads the record | The running stack drops its frames and starts at the entry |
| Any save (`8007CA64`, `8007CAF8`) | the running thread's registers | An older stack that claims this record is dropped at that moment, so two never compete |
| Removal of a process | nothing in the record, only the list | The stack stays until one of the events above. It resumes only if the game switches to that record again, as the original would |

So the comparison is exact for the way this game manages records. It isn't a
general proof for a program that copies a saved context somewhere and later
puts the same words back. `lift_fixture` covers that case too: once another
thread has saved in the record, restoring the old words stops with an error
and does not revive the old stack.

A restart loads no saved registers and leaves the record's address in `$s0`.
An earlier version of this work missed that. The process that followed
started with another `$s0`, which one later process read. The stricter
comparison below found it.

## Words that nobody set

The matching C of some functions reads registers or stack slots before
writing them. The value came from a compiler's register choice, a caller or
an earlier thread. Aurora V left all of them interpreted.

The lifter now finds such reads with a flow analysis and takes each rule from
a [table](../../../absolute-zero/lift/leftovers.tsv). Most inherit the real register
or stack word. Where that word is a variable of the caller or of an earlier
call, the function that owns the variable also writes it to the original's
register or stack word. The rope scan, for example, starts from the register
that held its caller's loop index.

Ten rows are different. A new process finds what the previous process in the
same record left. The game never clears records, so those words belong to
unrelated code, often from the stage before. They are the start of a hazard
animation, of damage pulses, of a rising flood's palette and of level sounds,
and whether an Earth pillar counts as dropped before its first drop.

Native frames cannot reproduce them, because a C compiler of today keeps
other values in other registers. The default mode therefore keeps the original
instructions for process bodies that change a saved register, and for the
few functions that would write one of those stack words. Whatever they call
is native. That rule comes from the [original
instructions](../../../byward/lift/README.md#exact-layouts), not from a
list of functions.

In 43 functions the analysis can't rule out a read of a local that nothing
set, mostly because it doesn't see that two conditions agree. None has a rule,
because none has happened in any run. If one does, the run prints a warning,
since the original's word is then unknown, and every comparison fails.

### What each word can change

| Kind | Reads in the campaign | Exact by default because |
|---|---|---|
| Ten recorded words, and 17 other registers in process bodies | all interpreted | the reader and every process body that changes a saved register run their original instructions |
| Rope scan, contact normal, scene leaf, layer sprites, image decoder | 118,607, 10,102, 37,189, 10,946 and 27,418, 0 differ | the function that owns the variable writes it there |
| Floor height in `actor_update_and_draw_list` | 37,376, some differ | its reader uses it only for a positive result, and `path_evaluate_motion` writes it for every positive result |
| Two caller-saved registers | 7, some differ | used only for argument values that no call site passes |

## Smaller limits

- A host service at a function's first instruction no longer blocks it. The
  lifted code runs when the service declines.
- Temple's hand-written bridges no longer block functions at the same
  addresses in other overlays.
- [C equivalents](../../../absolute-zero/lift/assembly.tsv) replace `sqrtf` and the
  four 64-bit division entries, which were hand-written assembly. The
  original division is short by one when a dividend is an exact power-of-two
  multiple of a divisor above 2^32. Every 64-bit division in recovered C now
  repeats that, so the operators that Omega XVII had to refuse are lifted too.
- The lifter handles label tables, up to 12 argument words and side effects
  in operands and arguments in GCC's order.
- [lift_holds.tsv](../../../config/lift_holds.tsv) keeps `wess_create_edit_sequence`
  (80083694), `wess_notify_marker` (80084C44) and `string_format` on the
  interpreter. They get no native body at all, so a direct native call cannot
  reach one. The fixture tests both ways in.

## Verification

`lockstep` runs two complete machines. The first runs only original
instructions. Nothing passes from it to the second. After each step it
requires equal memory outside [these ranges](../../../byward/lift/README.md#comparison-mode):
the stacks of the frame loop and host calls, the scheduler's saved context
and the saved context and stack of each thread. Two words may also differ if
both point into the same thread's stack. Inside those ranges it still
compares what a later process could read: nine saved registers and the listed
stack words of all 65 records. It fails if a read of an unset word has no
partner in the other machine.

### Default mode, own inputs

| Check | Result |
|---|---|
| `lockstep`, campaign, 37,376 steps | 0 differences, 2,416,502 thread switches, 2,114 restarts |
| `lockstep --temple`, 4,461 steps | 0 differences |
| `lockstep`, all 70 stage and checkpoint starts, 2,500 steps each | 0 differences in 175,000 steps |
| `lockstep --seed`, generated play in all eight stages, 24 runs | 0 differences in 96,000 steps, 9 runs to game over |
| `lockstep --stage=5 --seed=71 --steps=2500`, the Fire route that fails in the fast mode | 0 differences |
| Reads of unset words over these 97 runs | 0 without a partner, 0 without a rule, 0 wrong |
| `lift_compare`, strict, campaign and Temple | 5,754,300 and 280,128 calls, 0 differences |

### Fast mode

| Check | Result |
|---|---|
| `lockstep --fast`, campaign, own inputs | **Differs** at step 31,052, Fire's start, in 2 words. Every recorded sample still matches |
| `lockstep --fast --temple`, own inputs | 0 differences |
| `lockstep --fast --stage=5 --seed=71 --steps=2500`, own inputs | **Differs** at step 659: 3,044 words and the stage state. `fire_scan_player_jets.hits` is the one wrong read |
| The same three with `--oracle` | 0 differences. This shows only that those words are the whole cause |
| `lift_compare`, strict, campaign and Temple | 5,576,706 and 261,259 calls, 0 differences |

An earlier version of this work passed the original's leftover words to the
native machine by default and called the result a full match. That hid the
Fire difference. It also hid one in the default mode. At a Wind checkpoint
the camera is over a part of the scene without a mesh, and
`scene_draw_camera_leaf` then uses whatever `$s2` holds. Earlier notes on this
branch had called that value unused. The original has the last
sprite's offset there, or an address that the frame loop keeps. Both are
written now. Passing words from one machine to the other needs `--oracle` now
and only helps to find causes.

### Both modes

| Check | Result |
|---|---|
| `lift_compare --assembly`, strict | 1,937,576 operand pairs, 0 differences |
| `campaign_run.py`, both sound modes | Sigma VI digests |
| `aurora --campaign`, `--temple`, `--solo`, `--duel` with `--verify` | `7dc16d36`, `b1087c80`, `f33831c0`, `6d82f43a` |
| `temple_live` at four presentation rates | exit 4,381, `2c02fb00` |
| `campaign_paths` (70 cases), both modes and interpreted | identical |
| CTest, GCC and Clang Release, lifting required, no window | 16 of 16 on both |

The media-free `lift_fixture` covers the new parts without a ROM: switching,
restarting and reusing threads, a switch to itself, an interpreted partner, an
error below another stack, the rules of the default mode against hand-written
originals, a held function reached by dispatch and by a native call, pauses,
leftover words, wide division, evaluation order and label tables.

### Not run here

- Windowed play, Vulkan, Direct3D and audible output. This machine has no
  GPU or sound device. CI opens the window on software Vulkan without a ROM.
- The Sigma V lab comparison (`temple_run.py`) and `campaign_run.py
  --oracle`. They need the Unicorn package, which is not installed. The
  recorded digests they produced are checked instead.
- Steam Deck, a browser and a human playthrough. No console was compared.

## What still needs the interpreter

- **Process bodies, in the default mode.** Twelve functions make up 79% of the
  remaining fetches, nearly all of them loops that run once per frame, for
  particles, the HUD, scene triggers and pickups.
- **41 matched functions that are not lifted.** 30 belong to WESS and have
  static locals without known addresses. The others return structures, take
  variable arguments, probe a controller or are held. None ran in the campaign.
- **Original code without recovered C, builds without host stacks or without
  `pycparser`.**
- **Verification.** The interpreter is the reference for every comparison.

## Recommendations

1. To finish the job without recorded values, give the lifter the original
   register assignment. The matching compiler already decides which variable
   lives in `$s0`–`$s7` at each wait. With that map a native process body can
   write the same 12 words when it waits, and the default mode needs no
   interpreter. The bodies above are the place to start.
2. Keep `lockstep` with own inputs and `--seed` in every native campaign. It
   needs no tape and reaches game over, items and checkpoints that the
   reference route skips.
3. Keep the fast mode as the measure of what is left, not as a release option.
4. The next limits are elsewhere: guest memory is still big-endian and
   checked on every access, and pointers are guest words. Moving structures
   to host layout can now proceed one subsystem at a time, with paired
   machines as the test.

## Files

- [native/core/fiber.c](../../../byward/execution/fiber.c), [native/temple/context.c](../../../byward/execution/context.c) — host stacks and guest threads
- [native/temple/lift.c](../../../byward/execution/lift.c) — dispatch, the default mode's rule and the comparison of single calls
- [native/lift](../../../byward/lift/README.md) — lifter, leftover, pause and assembly tables
- [native/tests/lockstep.c](../../../absolute-zero/tests/lockstep.c), [lift_compare.c](../../../absolute-zero/tests/lift_compare.c) — private comparisons
- [tools/temple_execution.py](../../../tools/temple_execution.py) — measurement, with [campaign](../../../tracker/records/campaign-execution.json) and [Temple](../../../tracker/records/temple-execution.json) receipts

No matching source, manifest or research record changed.
