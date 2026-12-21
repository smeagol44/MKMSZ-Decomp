# Omega VIII · Midway engine correlation

Start at merged 00d9549, including all ten [Omega VII](../07/omega7.md)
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

The [Trilogy scanner and results](../../../research/midway-archive.md) compare intact
procedure extents in nine CPU windows. The [engine study](../../../research/midway-contracts.md)
records the identities of the other archives and separates scheduler,
allocation, animation, collision, DMA and player-dispatch observations
from remaining hypotheses. The [prior retail comparison](../../../research/midway.md) uses
another Trilogy build with different addresses. Both reports were
unmerged research until [Delta V](../../delta/delta5.md).

## Result references

Recovered by Delta V from the campaign report in
[PR #136](https://github.com/smeagol44/MKMSZ-Decomp/pull/136). The totals
agree with the [milestone history](../../../progress-history.tsv): 100 exact
functions and 19,484 bytes above intake, 71 IDO (12,540 bytes) and 29 GCC
(6,944 bytes), all resident. The digests below identify reports kept
privately at the time. They were not recomputed by Delta V.

| Input or result | SHA-256 |
|---|---|
| Clean USA Rev. 0 and the expected assembly, mixed and external SDK images | `9c18254abf6722b95aa782fcd310bd95f6bcf147da66beb77ce32ca90673ffc6` |
| c4710c7 report for the pinned growth check | `9c7ffbee566b8593a80bc1b30bc5e61f6341c40b648df5df122d0ba165f35974` |
| 00d9549 intake report | `40f84600117215b96b88684f8472499d0f818ae33ac5c427a64537f5a969b49d` |
| Batch 12 mixed report | `487e0976e373fc0a732a9eb612c9b625567d7d7d387c360f7821a4455b6f8b5e` |

The report's next-campaign list is complete or superseded. The player
process, the raw mesh emitter at 80019228 and the pool-pressure questions
were taken up by Omega X to XIII. See [Delta V](../../delta/delta5.md#what-the-next-campaign-should-know).

## Reproduction

Follow [the pinned N64 workflow](../../../targets.md). Retain the complete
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

See [the evidence standard](../../tasks/task8c-handoff.md#evidence-standard-used).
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

The [growth validator](../../../../tools/verify_growth.py) accepts those two
in-place changes only from their complete pre-promotion rows to their
respective stock digests, preserving order, names, bounds, units and
compiler. The input preflight checks the new digest when a transition
is required. The full verification checks the actual measured row and
the original ROM. An already matched row remains immutable. An unchanged
fallback earns zero bytes, a promotion earns the stock size once. The
historical work-package test retains the original fallback interval as
a fixture. No work assignment rule changes.

```sh
python3 tools/run_trace.py actor_insert "$ROM"
python3 tools/trial.py "$ROM" actors scene_pushes
PYTHONPATH=tools python3 -m unittest discover -s tests -p test_growth.py
python3 tools/verify_growth.py --omega6 "$OMEGA6_INTAKE"
```
