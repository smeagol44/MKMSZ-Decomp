# Task 10 · GCC switch recovery

Seven single-function GCC units add 5,176 matching code bytes to the Wind milestone. The mixed and external builds now also emit 92 relocated table entries (368 bytes). Only code contributes to the 340,156 of 811,908 mapped CPU bytes. This count includes the separate [2,148-byte Wind result](task10-wind.md).

## Independent boundaries

Each row has a direct call in its own scope, one contiguous flow extent, no shared bytes and no open exits. Ends are exclusive. A clone site supplies the next entry for Bridge and Wind. The other next entries are matched functions.

| Scope | Start | Bytes | Call site | Next entry | Table | Slots |
|---|---|---:|---|---|---|---:|
| Global | 800798A8 | 344 | 8000E858 | 80079A00 | 800AEEC0 | 6 |
| Global | 8007AA44 | 648 | 800799D4 | 8007ACCC | 800AF048 | 9 |
| Fire | 802EE6CC | 676 | 802EE5F0 | 802EE970 | 802F1850 | 7 |
| Fire | 802EE970 | 948 | 802EE600 | 802EED24 | 802F1870 | 19 |
| Bridge | 802EDDCC | 784 | 802ED7D4 | 802EE0DC (clone 802ED328) | 802F21B8 | 18 |
| Water | 802EE624 | 764 | 802EDB74 | 802EE920 | 802F2D88 | 17 |
| Wind | 802EF774 | 1,012 | 802EE96C | 802EFB68 (clone 802ED320) | 802F67D8 | 16 |

The compiler hoists the first table base into a saved register. The census and linker check the same high and low references. Fire, Water and Bridge share cases 0–10. The trigger layout is a partial view of observed accesses. Fire 802EE6CC has a 32-byte gap in its stack references, with unknown original purpose. Wind case 14 really adjusts a word and then clears it. Using the same four-word view as stage_start.c reproduces the ordering.

## Checks and scope

The placement manifest stores scoped addresses, counts and ordered SHA-256 digests. Each emitted function links at its stock address with its own read-only section. Verification checks the bounded dispatch, local HI16/LO16 references, local R_MIPS_32 relocation at every slot, ordered targets and exact digest. Only the slots enter the image, excluding the assembler's final alignment padding. The ROM build compares the complete reconstructed data regions as well as the code. No table words are supplied by the manifest.

The workbench and package scorer select placement by scope and extent. An exact text result must also pass the vector check. A differing text score alone never qualifies for promotion. Size probes without an end stay text-only. The ordinary all-function hash test still compiles the full manifest.

Run from the repository root after toolchain setup.

```sh
make census
python3 tools/switch_data.py baserom.z64 | cmp - config/switches.tsv
python3 tools/switch_scan.py baserom.z64
python3 tools/workbench.py check overlay_wind 802EF774 802EFB68 src/n64/overlays/wind/wind_trigger.c
make test verify verify-sdk
python3 tools/units.py
python3 tools/progress.py --census
python3 tools/progress_dashboard.py --check
```

## Next work

The scan checks 35 bounded sites in 32 game functions. It excludes the unguarded action array at 80028FA4 and seven SDK or exception sites. The 25 remaining extents include 16 over 512 bytes totaling 24,088 bytes. Some still need independent entry evidence. Inspect build/switch_scan.tsv for dispatch liveness and intervals without direct stack references. Gaps are hypotheses. Address-taking and unsupported accesses suppress the estimate.

Prioritize Bridge 802ED888 and Water 802EDC0C. Both have a 32-byte gap above the argument area. Reuse the verified trigger layout and compare the scheduled stores. Then test the two- and three-vector units at 8003C2E8 and 8003C42C. The linker expects contiguous vectors in emission order. No multi-vector function is admitted here. Other read-only payloads, split vectors and new hoisted-base patterns still need independent evidence.
