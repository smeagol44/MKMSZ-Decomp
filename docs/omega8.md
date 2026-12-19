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
