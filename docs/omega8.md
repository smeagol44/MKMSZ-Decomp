# Omega VIII · Midway engine correlation

Start at merged 00d9549, including all ten [Omega VII](omega7.md)
production batches. The [experiments in #118](https://github.com/smeagol44/MKMSZ-Decomp/pull/118)
and [#122](https://github.com/smeagol44/MKMSZ-Decomp/pull/122)
are separate evidence. Counts are proposals until independent review
and merge. Only full, scoped, stock-matching C bodies earn credit.

| Batch | New exact | New bytes | Cumulative exact | Matching bytes | Of 811,908 |
|---|---:|---:|---:|---:|---:|
| Intake | 0 | 0 | 2,008 | 592,856 | 73.0201% |
| 1 · [Sequence controls and markers](omega8-api.md) | 17 | 2,396 | 2,025 | 595,252 | 73.3152% |
| 2 · [Track queue](omega8-queue.md) and [seeks](omega8-positions.md) | 23 | 3,432 | 2,048 | 598,684 | 73.7379% |
| 3 · [Actor insertion](omega8-actor.md) and [Earth restart](omega8-earth.md) | 2 | 648 | 2,050 | 599,332 | 73.8177% |
| 4 · [Animation, pursuit and trigger checks](omega8-gameplay.md) | 15 | 2,096 | 2,065 | 601,428 | 74.0759% |
| 5 · [Layer sprites and clipped faces](omega8-scene.md) | 2 | 1,964 | 2,067 | 603,392 | 74.3178% |
| 6 · [Loaders](omega8-audio.md), [data](omega8-data.md) and [edit settings](omega8-edit-space.md) | 17 | 1,192 | 2,084 | 604,584 | 74.4646% |
| 7 · [Sequence interpreter, muting and pitch](omega8-audio.md) | 4 | 2,116 | 2,088 | 606,700 | 74.7252% |
| 8 · [Projectiles and projection](omega8-projection.md) | 8 | 984 | 2,096 | 607,684 | 74.8464% |
| 9 · [Synthesizer voice start](omega8-audio.md#voice-start) | 1 | 836 | 2,097 | 608,520 | 74.9494% |
| 10 · [Status](omega8-status.md) and [active queries](omega8-active.md) | 9 | 2,568 | 2,106 | 611,088 | 75.2657% |
| 11 · [Scene vertex projection](omega8-scene.md#vertex-projection) | 1 | 604 | 2,107 | 611,692 | 75.3401% |
| 12 · [Split vector arithmetic](omega8-projection.md#projection-and-controller-contracts) | 1 | 648 | 2,108 | 612,340 | 75.4199% |

## Archive evidence

The [Trilogy scanner and results](midway-archive.md) compare intact
procedure extents in nine CPU windows. The [engine study](midway-contracts.md)
records the identities of the other archives, including the difference
between the Windows source and distribution. It separates scheduler,
allocation, animation, collision and DMA observations from remaining
hypotheses. The [prior retail comparison](midway.md) uses another
Trilogy build with different addresses.

## Reproduction

Follow [the pinned N64 workflow](targets.md). Retain the complete
00d9549 mixed report and the preceding batch report outside all build
directories. Use a clean checkout for each snapshot and set ROM and
ULTRA to the owner's local inputs. Historical archives are unnecessary
for compiling, comparing or testing the production C.

```sh
make n64-check PREVIOUS="$INTAKE"
python3 tools/verify_growth.py "$PRIOR"
make test
make quality
python3 tools/progress.py --census
```

See [the evidence standard](task8c-handoff.md#evidence-standard-used).
Independent object boundaries can establish an otherwise unreferenced
entry. They do not establish retail use. The original names below and
in the linked reports refer only to the specified comparison builds.
Do not assign them to the target. Keep the commercial archives and all
local outputs private.

## Verifying the two fallback promotions

The [actor loop](omega8-actor.md) and [Earth restart](omega8-earth.md)
were existing nonmatching C entries. The former preserves a full
comparison loop with a compiler barrier, the latter uses a local register
initialized to 0x300. Neither requires a new address or ownership split.

The [growth validator](../tools/verify_growth.py) accepts those two
in-place changes only from their complete pre-promotion rows to their
respective stock digests, preserving order, names, bounds, units and
compiler. The input preflight checks the new digest when a transition
is required. The full verification checks the actual measured row and
the original ROM. An already matched row remains immutable. An unchanged
fallback earns zero bytes, a promotion earns the stock size once. The
historical work-package test retains the original fallback interval as
a fixture. No work assignment rule changes.

```sh
python3 tools/trace_actor_insert.py "$ROM"
python3 tools/trial.py "$ROM" actors scene_pushes
PYTHONPATH=tools python3 -m unittest discover -s tests -p test_growth.py
python3 tools/verify_growth.py --omega6 "$OMEGA6_INTAKE"
```

## Result and regression references

**100 exact functions and 19,484 bytes** add 2.3998 percentage points.
All are resident. Two are in-place fallback promotions and 98 add new
rows. The 2,008 intake matches retain their complete measured rows.
IDO audio adds 71 functions and 12,540 bytes. GCC adds 29 and 6,944
bytes. Twelve additions are at least 512 bytes. The remaining 199,568
mapped bytes include 424 bytes of maintained assembly and alignment.
No credit was added for SDK replacements, tables, private BSS, gaps
or extra IDO compiler context.

The largest new body is the 1,240-byte clipped face emitter at 8001ACF4.
The 920-byte sequence tick at 80085C8C was the largest strict Trilogy
match recovered. The 836-byte voice start at 80086344 has different
gain and priority rules in the two games. See also the
[player dispatch comparison](omega8-dispatch.md) for a case where
importing the older check would suppress three MKMSZ requests.

Compare the SHA-256 digests locally. Keep the reports private.

| Input or result | SHA-256 |
|---|---|
| Clean USA Rev. 0 and expected assembly, mixed and external SDK images | `9c18254abf6722b95aa782fcd310bd95f6bcf147da66beb77ce32ca90673ffc6` |
| c4710c7 report for the pinned growth check | `9c7ffbee566b8593a80bc1b30bc5e61f6341c40b648df5df122d0ba165f35974` |
| 00d9549 intake report | `40f84600117215b96b88684f8472499d0f818ae33ac5c427a64537f5a969b49d` |
| Batch 12 mixed report | `487e0976e373fc0a732a9eb612c9b625567d7d7d387c360f7821a4455b6f8b5e` |

All 15 production probes linked above passed on the combined tree.
The paired probes cover 24 independently located functions per port.
The stock scene checks include 146,355 face references. The insertion
replay covers 4,320 steps. Rerun the existing [contract](task13.md)
and [timing](omega5.md) checks as well.

```sh
python3 tools/engine_contracts.py "$ROM"
python3 tools/trace_input_history.py "$ROM"
python3 tools/pickup_timing.py --rom "$ROM" --ps1 "$PS1"
make pickup-replay
make coverage
python3 tools/gap_audit.py "$ROM"
```

The source audit against 00d9549 adds no disagreements. Signature groups
for review stay at 127, object groups drop from 70 to 69 and unresolved
names stay at 22. The host syntax checks are a portability inventory.
Using GCC 14.2.0 on Linux, 32-bit rejections remain 19. The 64-bit count
changes from 880 of 1,119 units to 891 of 1,172. Twelve additional units
include the existing 32-bit actor/controller layout checks and one old
unit stops failing. Keep the target-size checks intact. The stock probes
use bounded synthetic states and selected original data. They cannot
establish full-game reachability, audiovisual quality or safety of
arbitrary inputs.

## Next campaign

1. **Measure pool pressure at actual use sites.** The updated disjoint
   inventory has 59,408 bytes in contract review. Record successful and
   failed allocations, free counts, process type and lifetime across waits.
   Start with the two clone-result stores in the separate 9,520-byte
   8002BADC collision hold and the auxiliary actor paths in 800304C0.
   Include exact depletion of chip damage. Recheck the outstanding
   [Task 13 call sites](task13.md) against these records.
2. **Watch [request storage](omega8-dispatch.md#remaining-proof).** All
   97 direct map setups and all 37 direct request writes are accounted
   for under the stated assumptions. Check aliases and lifetime during
   controller replacement, then revisit the 8,480-byte player process.
3. **Separate the raw mesh path.** 80019228 has one established caller
   at 80019200 with shift 6 and a null tile argument. The [scene file
   checks](omega8-scene.md) cover deduplicated records. Establish raw
   face and color alignment, direct texture bounds and the optional
   biased tile path before retrying the 2,556-byte floating-point leaf.
   Keep its three 16-byte projected records distinct from the narrowed
   records in the 0xA8 frame. See [the older trial](https://github.com/smeagol44/MKMSZ-Decomp/pull/118).
4. **Use the [two short leads](omega8-projection.md#remaining-short-leads-outside-coverage)**
   to test profile improvements. The [four remaining WESS
   placements](midway-archive.md#what-changed-during-omega-viii)
   each need a specific new contract or defined exact expression.
   Keep 80025ED4 and 80056A8C with their existing owners.

The next whole-instruction threshold for 80% is 649,528 bytes, a gap
of 37,188. Inventory sizes are review estimates. No part of a held
implementation or historical match contributes to the numerator.
