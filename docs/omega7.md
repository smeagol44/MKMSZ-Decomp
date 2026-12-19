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
