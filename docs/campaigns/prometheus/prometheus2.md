# Prometheus II — breaking free

The reference campaign no longer needs the MIPS interpreter for any
recovered function. Over its 37,376 steps from Temple to Prison the
interpreter fetches 26,115 original instructions, down from 1,352,392,405
after Aurora V. All of them are in one routine that has no recovered C yet,
the inventory menu at 80073588. The Temple route fetches none.

The campaign still prints Sigma VI's digest. Two machines, one original and
one native, also agree on all 8 MB of RAM after every step.

## Result

| Reference campaign, 37,376 steps | Interpreter only | Aurora V | Now |
|---|---:|---:|---:|
| Instruction fetches | 19,315,551,878 | 1,352,392,405 | 26,115 |
| Fetches inside matching C | | 1,194,468,718 | 0 |
| Matched functions still interpreted | | 521 | 0 |
| Matched functions running as C | | 396 | 917 |
| Lifted at build, of 2,284 | | 972 | 2,250 |

Measured with `tools/temple_execution.py` at a5e906e. The [Temple
receipt](../../../tracker/records/temple-execution.json) went from 59,469,517
fetches to 0. Both baselines are unchanged.

The remaining work after Aurora V, by the reason it was interpreted, and
what removed it:

| Reason | Functions | Fetches | Removed by |
|---|---:|---:|---|
| Reads a register or stack word nobody set | 26 | 726,354,097 | Leftover rules |
| May switch threads, or calls something that may | 444 | 350,714,808 | Threads on host stacks |
| Indirect call to an unknown target | 20 | 109,344,414 | Threads on host stacks |
| Lifted but blocked by a hook inside it | 16 | 3,087,215 | Services that decline, pauses, bridge scope |
| Evaluation order, computed `goto`, argument count | 15 | 4,968,184 | Lifter |
| Context switch assembly | | 76,706,420 | Host stacks |
| 64-bit division and `sqrtf` | | 81,191,152 | C equivalents |
| Inventory menu, not recovered | | 26,115 | Still interpreted |

## Guest threads on host stacks

The original scheduler saves 12 registers in a thread record and loads
another set. Native code cannot resume from such a record, so every function
that could wait had to stay interpreted, with all its callers. That was the
largest architectural limit.

Each guest thread now owns a [host stack](../../../native/core/fiber.h):
fibers on Windows, `ucontext` elsewhere. The [context
module](../../../native/temple/context.c) replaces the four assembly
routines. The guest's record remains the only authority on what runs next.
A switch writes the same words as before and resumes a host stack only if
the target record is exactly what that stack left there. If the game has
rewritten it, for a new thread, a restart or a reused slot, a clean stack
starts at the record's entry. The scheduler itself is unmodified recovered
C.

This holds for any mix of native and interpreted frames. It needs no list of
processes and knows nothing about the game except the record's layout.
Indirect calls became safe with it, because their target may now switch.
Without host stacks, as in a browser build, these functions fall back to the
interpreter as before.

The frame loop never returns, so it also owns a stack and pauses at three
[listed points](../../../native/lift/pauses.tsv) where the host presents a
frame or delivers a retrace.

## Words that nobody set

The matching C of 26 active functions reads registers or stack slots before
writing them. The value came from a compiler's register choice, a caller or
an earlier thread. Aurora V left all of them interpreted.

The lifter now finds such reads with a flow analysis and takes each rule from
a [table](../../../native/lift/leftovers.tsv). Most inherit the real register
or stack word. Three functions also publish a variable to the register where
later code expects it. One example is the rope scan, which starts from the
register that held the caller's loop index.

Ten values are fixed. They depend on which unrelated thread last used the
same record, so they are leftovers of code from the previous stage. Native
frames cannot reproduce that. The table holds what the original machine had
in the reference campaign. On other routes the original could have held
something else. The effects are small: the phase of a hazard animation, of
damage pulses and of level sounds, and whether an Earth pillar counts as
already dropped before its first drop.

A read without a rule returns zero, is counted and stops strict comparison.
None occurred.

## Smaller limits

- A host service at a function's first instruction no longer blocks it. The
  lifted code runs when the service declines.
- Temple's hand-written bridges no longer block functions at the same
  addresses in other overlays.
- [C equivalents](../../../native/lift/assembly.tsv) replace `sqrtf` and the
  four 64-bit division entries, which were hand-written assembly. The
  original division is short by one when a dividend is an exact power-of-two
  multiple of a divisor above 2^32. The equivalent keeps that.
- The lifter handles label tables, up to 12 argument words and side effects
  in operands and arguments in GCC's order.

## Verification

| Check | Result |
|---|---|
| `lockstep`, campaign, RAM after each of 37,376 steps | 0 differences, 2,416,502 thread switches |
| `lockstep`, Temple | 0 differences in 4,461 steps |
| `lockstep`, all 70 stage and checkpoint starts, 2,500 steps each | 0 differences in 175,000 steps |
| `lockstep --seed`, generated play in all eight stages | 0 differences in 96,000 steps, 9 runs to game over |
| `lift_compare --campaign`, strict | 5,576,706 calls, 0 differences |
| `lift_compare`, Temple and selectors 1–5, strict | 372,448 calls, 0 differences |
| `lift_compare --assembly`, strict | 1,937,576 operand pairs, 0 differences |
| `campaign_run.py`, both sound modes | Sigma VI digests |
| `aurora --campaign`, `--temple`, `--solo`, `--duel` with `--verify` | `7dc16d36`, `b1087c80`, `f33831c0`, `6d82f43a` |
| `temple_live` at four presentation rates | exit 4,381, `2c02fb00` |
| `campaign_paths` (70 cases), native and interpreted | identical |
| CTest, GCC and Clang Release | 16 of 16 on both |

`lockstep` is new. A compared call cannot cover code that waits, because two
runs cannot share a thread switch. Two complete machines can. The first runs
only original instructions, and after each step every word outside thread
stacks and saved registers must match. It passes leftover words from the
first machine to the second and counts them. With `--own-leftovers` the
native machine keeps its own. The campaign then differs once, in three words
at Fire's start, and still matches every recorded sample.

The media-free `lift_fixture` covers the new parts without a ROM: switching,
restarting and reusing threads, an interpreted partner, an error below
another stack, pauses, leftover words, evaluation order and label tables.

### Not run here

- Windowed play, Vulkan, Direct3D and audible output. This machine has no
  GPU or sound device. CI opens the window on software Vulkan without a ROM.
- The Sigma V lab comparison (`temple_run.py`) and `campaign_run.py
  --oracle`. They need the Unicorn package, which is not installed. The
  recorded digests they produced are checked instead.
- Steam Deck, a browser and a human playthrough. No console was compared.

## What still needs the interpreter

- **Code without recovered C.** Only the inventory menu ran, in the campaign
  and in 24 generated runs over all eight stages. Omega XVII recovers it in
  PR #192. A trial merge of both branches lifted it with no change here. The
  campaign then fetched 0 instructions, with the same digest and 0 memory
  differences.
- **34 matched functions that are not lifted.** 30 belong to WESS and have
  static locals without known addresses. The others are a variadic call and
  three controller probes. Host services replace all of them.
- **Builds without host stacks or without `pycparser`.**
- **Verification.** The interpreter is the reference for every comparison.

## Recommendations

1. Once this and Omega XVII are both on main, repeat both measurements and
   update the receipts.
2. If an Earth, Water or Fire hazard ever looks out of phase on a new route,
   start with the ten fixed values.
3. Keep `lockstep --seed` in every native campaign. It needs no tape and
   reaches game over, items and checkpoints that the reference route skips.
4. The next limits are elsewhere: guest memory is still big-endian and
   checked on every access, and pointers are guest words. Moving structures
   to host layout can now proceed one subsystem at a time, with paired
   machines as the test.

## Files

- [native/core/fiber.c](../../../native/core/fiber.c), [native/temple/context.c](../../../native/temple/context.c) — host stacks and guest threads
- [native/lift](../../../native/lift/README.md) — lifter, leftover, pause and assembly tables
- [native/tests/lockstep.c](../../../native/tests/lockstep.c), [lift_compare.c](../../../native/tests/lift_compare.c) — private comparisons
- [tools/temple_execution.py](../../../tools/temple_execution.py) — measurement, with [campaign](../../../tracker/records/campaign-execution.json) and [Temple](../../../tracker/records/temple-execution.json) receipts

No matching source, manifest or research record changed.
