# Delta VII native component fixtures

Host-side tests only. Nothing here is included by `src/`, linked into an N64
build or used by the matching pipeline. The production probes compile
unmodified `src/` units with host compilers; they never edit them. See
[Delta VII](../../docs/campaigns/delta/delta7.md).

| File | What it checks | Oracle |
|---|---|---|
| [production_inventory.c](production_inventory.c) | `inventory.c` (5 functions) over all 1,024 occupancy masks, and `evaluate_power_tier` over every Wiki threshold edge, 13 stage IDs and the clamp rule | `tools/delta7_oracles.py`, from `config/contracts/pickups.tsv` and the thresholds in `tools/traces/inventory/trace_inventory_use.py` |
| [production_selection.c](production_selection.c) | `inventory_selection.c`, a layout-only unit: run at 32 bits, its 64-bit rejection by `actors.h` recorded with the cause | the selection contract in `config/contracts/pickups.tsv` |
| [production_transform.c](production_transform.c) | 16 fixed-point and 16.16 helpers from 10 math units, a big-endian codec for the 32-byte `Transform` record, and one out-of-range block that is undefined in C | stated Q12, wrap, truncation and binary32 rules |
| [responsiveness.c](responsiveness.c) | How soon an abrupt input shows: pose, first motion and full new state, drawing the latest state or interpolating, at 7 rates and a jittered schedule | closed form from the tick and frame times |
| [lifetime.c](lifetime.c) | Overlay-scoped code references (bank, address, load) against an address-only table, and the palette cache's reference counts and bulk release | the scoped-reference rules and the palette contract in `config/contracts/pickups.tsv` |
| [character/example.json](character/example.json) | A custom-character manifest that names a generated 4 KiB source by size and digest; read by `tools/aurora_character.py` | `tests/host/test_delta7.py` |
| [shell/](shell/) | Aurora shell prototypes: a dependency-free fixed-step core, an SDL2 event adapter and a headless Dear ImGui overlay | the core's own simulation digest |

Run `make delta7-experiments` (writes `build/delta7.json`) and
`make aurora-prototypes` (writes `build/aurora-proto.json`). Output lines
starting with `hazard` are recorded and never compared. Lines starting with
`fp` depend on IEEE binary32 evaluation and are compared strictly only where
the configuration evaluates binary32 without x87 excess precision or
contraction. Each `DELTA7_MUTANT_*` define breaks one rule and must fail. The
oracle mutants in `tools/delta7_oracles.py` are plausible misreadings of each
production contract and must disagree with the unmodified production output.
The Delta VI output layer ([emit.h](../delta6/emit.h)) is shared.
