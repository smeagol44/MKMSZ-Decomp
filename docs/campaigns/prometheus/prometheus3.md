# Prometheus III — independence

Aurora has one mode now, and it is faithful. The reference campaign from Temple
to Prison interprets @CAMP@ original MIPS instructions, down from 411,479,914
in the faithful mode of [Prometheus II](prometheus2.md). Its output is
identical, and no recorded game value is left anywhere.

It isn't zero. @LEFTN@ functions that run in the campaign stay on the interpreter
[for the reasons below](#what-still-needs-the-interpreter).

## Result

| Reference campaign, 37,376 steps | Interpreter only | Prometheus II, faithful | Prometheus III |
|---|---:|---:|---:|
| Instruction fetches | 19,315,551,878 | 411,479,914 | @CAMP@ |
| Matched functions running as C | | 421 | @CEXACT@ |
| Lifted at build, of 2,374 | | 2,333 | 2,360 |

| Temple route, 4,461 steps | Interpreter only | Prometheus II, faithful | Prometheus III |
|---|---:|---:|---:|
| Instruction fetches | 432,305,327 | 22,797,376 | @TEMPLE@ |

Measured with `tools/temple_execution.py` at @REV@, with Sigma VIII and
Omega XVIII merged. Prometheus II also reported 0 fetches for an optional fast
mode. That mode took a few words from a recording and was wrong on some routes.
It is removed, so its 0 isn't comparable with any figure here.

## The problem

The game reuses process records without clearing them. A new process finds the
saved registers and stack words of the one before it, and some game code reads
them. So a native function that waits, or that runs inside a process, has to
leave the same words behind as the original. A C compiler of today keeps other
values in other registers. Prometheus II therefore kept those functions on the
interpreter, or replaced the words with recorded values in its fast mode.

692 functions can wait inside a process and change a saved register. That is
too many for a list made by hand.

## Exact layouts

[layouts.tsv](../../../native/lift/layouts.tsv) holds one row for each of
@ROWS@ functions. A row gives the original's frame size, where it saves each
register, the return address of each call, and what every saved register and
kept stack word holds at every call. The lifter builds the native function
around that row: its locals sit at the original's offsets in guest memory, and
registers are set at the points that the row names. A thread record written in
the middle of such a function has the original's words.

The [guide](../../../native/lift/README.md#exact-layouts) explains the format.

**Rows survive renaming.** A row is keyed by scope and address, and a
fingerprint of the lowered code without its names decides if it still applies.
Sigma VIII was the test: it renamed 2,295 functions and changed most files while
this work was open. @SURVIVE@ rows still applied after the merge. The other 69
functions had real changes in their code, so the build named each one and
ignored its row until it was derived again.

**Rows are derived, not written.**
[derive.py](../../../native/lift/derive/derive.py) runs each original function
beside a traced native build on generated state and during play. It keeps a
rule only if it holds in every run. A function with anything unexplained gets
no row. The rules state relations such as "this register holds local 3 shifted
right by 8". They hold no recorded game values.

**This is evidence, not proof.** A path that no run reached carries a marker.
If play reaches it inside a process, the run says so, and strict comparison
and `lockstep` fail.

## Other blockers removed

- 28 more functions convert to native code. Most belong to the WESS sound
  driver and have static locals, whose addresses now come from
  [ido_bss.tsv](../../../config/ido_bss.tsv).
- The build has no `fast` setting, and
  [leftovers.tsv](../../../native/lift/leftovers.tsv) has no recorded values.
  Words that come from another thread are marked `thread`.

## Verification

`lockstep` runs two complete machines, one on original instructions only and
one on native code, with nothing passed between them. After every step it
compares memory, stage state, the saved registers of all 65 process records and
the stack words that new processes read.

@VERIF@

### Not tested

- A GPU, a real game window or audible sound. This machine has neither a GPU
  nor a sound device.
- Steam Deck, a browser, a console and a human playthrough.
- Fortress, Wind and the last routes as one continuous campaign. The stage and
  checkpoint starts and generated play above do cover them.

## What still needs the interpreter

@LEFT@

- **14 matched functions that are not lifted.** Four return a structure, one
  takes variable arguments, one passes too few arguments since its callee moved
  into the same file, two have a static local that the lifter can't place,
  three controller probes read words with no known place, and three are
  [held](../../../config/lift_holds.tsv). None ran in the campaign.
- **Original code without recovered C, and builds without host stacks or
  `pycparser`.**
- **Verification.** The interpreter is the reference for every comparison.

## Where to continue

@NEXT@

No matching source, manifest or research record changed.
