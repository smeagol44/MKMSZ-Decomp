# Checking individual N64 units

Use this while iterating on C. Start with the [normal toolchain](../../README.md#build)
and a trusted `functions-O2.json` saved outside the working build after full
verification of the prior tree.

```sh
# Check all peers of the two assembly fallbacks. Show a linked diff for one.
python3 tools/trial.py "$ROM" actors scene_pushes --diff earth_boss_run --against "$SAVED"

# Try a complete local replacement unit with the manifest's compiler profile.
python3 tools/trial.py "$ROM" audio_state --src src/n64/resident/audio/wess/wess_system_state.c --against "$SAVED"

# Diagnostic only, with no regression assertion.
python3 tools/trial.py "$ROM" bridge_event stage_save --diff all
```

The selector accepts manifest **unit** names. Unknown units fail. Select every
consumer of any changed header yourself. A source override applies to one
complete unit. Use the [workbench](../../tools/workbench.py) for isolated,
unmanifested experiments. Partial output and link failures now fail the trial.
Temporary compiler artifacts are removed on exit. This tool leaves existing
build reports and linked objects intact.

The trial uses the same compiler and linker path as a full build, including
scope-specific symbols, joint IDO objects, private BSS, GCC debug and assembler
profiles and reviewed literal or switch placements. At -O2, relocated data
for matching units is also compared with stock at its mapped location.
The program checks linked starts as well as emitted code. The optional
`--against` mode requires -O2 and compares all selected rows in manifest order,
including peer membership, first differences and emitted hashes of fallback C.
It fails on drift. A known unchanged fallback still prints `diff`.

The comparison covers selected units only. It trusts the supplied report and
cannot certify its provenance, trigger dependent builds, establish C semantics
or award coverage. Retain the full clean verification, digest and review gates.

## Understanding edits

Previously a changed direct call destination or indirect call register could
yield zero disassembly edits. The workbench and unit diff now retain the linked
word, typed operand and delay policy. Edit distances from older logs can
therefore differ. The block alignment in `tools/divergence.py` retains its
historical opcode costs and reports changed transfer details separately.
A register name alone cannot establish an indirect destination or a prototype.

## Intake checks at c4710c7

Both fallbacks and their peers reproduced all 23 output rows. The 516-byte
`earth_boss_run` differed at two words. The action constant and a call argument
traded positions, one in a conditional branch delay slot. The 132-byte
`actor_list_insert` emitted 88 bytes with 31 differing word positions, including
the missing tail. These remain distinct scheduling and shape problems.

Replay all 15 joint IDO units and 26 GCC units with data placements below.
Those 41 units reproduced 71 exact functions (26,092 code bytes). Data is
verified separately and contributes no coverage. The full project has 1,079
units. The list is generated from the current manifest.

```sh
PYTHONPATH=tools python3 - "$ROM" "$SAVED" <<'PY'
from collections import Counter
import sys
import gcc_data, native, trial
from layout import read_rom

rows = native.records()
ido = Counter(r["unit"] for r in rows if r["compiler"] == "ido")
units = {r["unit"] for r in rows if ido[r["unit"]] > 1 or gcc_data.for_row(r)}
trial.trial(read_rom(sys.argv[1]), sorted(units), against=sys.argv[2])
PY
PYTHONPATH=tools python3 -m unittest discover -s tests -p test_unit_trial.py
PYTHONPATH=tools python3 -m unittest discover -s tests -p test_transfer_diagnostics.py
```
