# Omega VII · N64 production ledger

Begin at merged `8f14f4a` after [Omega VI](omega6.md). All numbers are
cumulative proposals until reviewed and merged. The denominator remains
811,908 mapped CPU bytes. The first whole instruction at 80% requires
649,528 verified bytes. Count complete matching functions once per bank.
Retain the two C fallbacks in the compiler report, with assembly in the ROM.

| Batch | Added functions | Added bytes | Exact functions | Exact bytes | Coverage | Gap |
|---|---:|---:|---:|---:|---:|---:|
| Intake | 0 | 0 | 1,960 | 567,004 | 69.8360% | 82,524 |
| 1 | 5 | 1,964 | 1,965 | 568,968 | 70.0779% | 80,560 |
| 2 | 6 | 5,040 | 1,971 | 574,008 | 70.6987% | 75,520 |
| 3 | 7 | 2,464 | 1,978 | 576,472 | 71.0021% | 73,056 |
| 4 | 8 | 4,004 | 1,986 | 580,476 | 71.4953% | 69,052 |
| 5 | 5 | 4,916 | 1,991 | 585,392 | 72.1008% | 64,136 |

## Verification

Use separate clean working directories and the [pinned verification
workflow](targets.md). Save the intake report outside the build directory.
Set `ROM` and `ULTRA` to private paths as described there.

```sh
make n64-check OMEGA6=1 PREVIOUS="$SAVED"
make test
make quality
python3 tools/progress.py --census
```

The campaign uses the same complete intake report as Omega VI. Compare
each later batch against its predecessor with
`python3 tools/verify_growth.py "$PRIOR"` as well. Each static finding
below is for N64 USA Rev. 0. Retain [semantic holds](task13.md), shift
holds, scope identities and the [current approach](current-approach.md).
No game data or PS1 code is part of a promotion.

## Batch 1 · Resident decisions and display, Wind trigger

The [distance decision](omega7-early.md) and [random comparison](omega7-render.md)
add 648 bytes. The [glyph renderer](omega7-glyph.md) and
[counter process](omega7-battle.md) add 1,192. The [Wind process](omega7-earth.md)
adds 124 including its frame-specific restore. The 14 selected units
produced 21 exact functions. The glyph header fixes the argument type
at the call sites, and the two new bindings are recorded in the
[register ledger](register-constraints.md). No change to the allocation
policy, queue capacity or scheduler is implied.

## Batch 2 · Actor update, decisions and stage processes

The [actor strip](omega7-strip.md) contributes 1,112 bytes from the
800184F0 call. The [decision tables and restart](omega7-early.md)
add 2,204. The [Water trigger scan](omega7-water.md) adds 1,116 and
the [Fortress award loop](omega7-earth.md) adds 608. All 40 outputs
in ten selected units matched, including the existing stubs. The
two overlay routines preserve incoming register state on the specific
paths described in the ledger. They ignore clone results.

The 640-byte [aim trial](../experiments/omega7/aim.c) reproduced
the instructions, including both divide traps. The possible signed
overflow keeps it outside the manifest and all totals above.

## Batch 3 · Cross-build entry evidence

Seven previously unanchored N64 functions now have independent evidence
for their boundaries. The [byte scalers](omega7-scaling.md) have 13
direct calls across the two PS1 entries. The [capture and triple routines](omega7-paired.md)
and [three processes](omega7-loops.md) use ordered surrounding frames
and distinctive behavior across independent builds. Live N64 use remains
unknown. See the individual reports for required inputs and differences.
The neighboring holds at 8005D9EC and 80063080 stay in assembly.

All seven functions in five units match with GCC -O2. The two replay
commands exercised 37 scripted cases per machine and another 15 on N64,
including empty and occupied pools. In particular, 8005DDF8 explicitly
transfers control on allocation failure. No new allocator guarantee or
platform equivalence is assumed.

## Batch 4 · Thread startup, drawing and path search

The [resident startup and display](omega7-early.md) work recovers
the 80000450 game entry after the assembly trampoline. The SDK saves
an initial stack pointer 16 bytes below each supplied top. The shared
thread declaration gives all callbacks their unused pointer parameter.
The swap uses the published slot, with no change to the effect of
stray messages. [Draw setup](omega7-draw-start.md) preserves address
conversion on the 32-bit target. [Path search](omega7-render.md)
uses the existing spline convention and GCC -O2 -g to keep the sampling
and rounding order. [Fire and Earth](omega7-earth.md)
use bank-specific process and restart evidence.

All 57 outputs in 20 selected units matched. The new fixed register
is a local allocation for the PAL mode update. Fortress 802EFD2C remains
in assembly pending proof of non-stream producers.
The SDK functions, trampoline and preceding setup data earn no credit.

## Batch 5 · Scenery, panel lifetime and display handoff

[Scene traversal](omega7-scene-tree.md) adds 1,932 bytes on the
actor-update path. The 17 stock inputs establish the shift domain
and 239,524 object references. The alternate path preserves s2 as
machine state even when it skips projection. [Book dispatch and
the single-image page](omega7-render.md) add 2,552 bytes. The stock
resource probe checks allocation lifetimes across forward and rewind
schedules. These results apply only to the documented presentation
phase. The two panel holds remain in assembly. The [type-4 stream
and display submission](omega7-early.md) add 432 bytes.

Nine units produced 43 exact outputs. The register inventory covers
55 constrained functions. Compared with the intake, the source audit
reports 127 signature groups for review, down from 129, and 70 object
groups, unchanged. See the O32 qualifications on the panel call.

```sh
python3 tools/scene_leaves.py "$ROM"
python3 tools/trace_panel_resources.py "$ROM"
```
