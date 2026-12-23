# Omega · Earth overlay

Scope is USA Rev. 0 file 9C, loaded at 802ECE30. All ranges below are
half-open and have a single closed, unshared range in the stock census
at b2a03e3. Evidence is static. Run `make census` before promotion to
check `build/entries.tsv`, `build/flow.tsv` and `build/process_entries.tsv`.
The workbench commands use a clean `baserom.z64` and GCC 2.7.2 at -O2.

## 802F029C–802F05F4 · 856 bytes

Earth 802F2038 in `earth_pillar.c` installs 802F2F94 as the player action.
At 802F2FF8 that action clones 802F029C with type 15 hex. The handler
writes trigger 11's +14 hex flag, takes a signed halfword ID from
802F5C2C and reads the vertex index through +4 of a 0x48-byte record.
The first halfword in the 6-byte vertex is set to 0x2A. The index
pointer is fetched again after the phase wait and the value is advanced
three times. Using the first element of the table and a local 0x30 step
resolved the initial 11 edits. The other vertex components are inferred
from the same stride and pointer table in `temple_crushing_column.c`.

The conditional load of 24 hex follows the existing 802F2038 arena
sequence, including both 0x80-byte particle records. The type 50 hex
clone receives the raw argument word 0xFFFA991C in the +6F8 slot.
All clone results are ignored. The code polls by type before restoring
file 88 hex. Neither clone success nor gameplay behavior was tested.

```sh
python3 tools/workbench.py check overlay_earth 802F029C 802F05F4 src/n64/overlays/earth/earth_flying_monk.c --dir build/check-802F029C
```

## 802F36C0–802F3B14 · 1,108 bytes

The type 15 hex clone is at Earth 802F0E44 in 802F0B7C. Earth 802EFBE4
clones 802F0B7C at 802EFE10. The resident Earth setup at 8000E800
loads file 9C on its fresh-load path and calls 802EFBE4 at 8000ED7C.

The region array and frame index follow the maintained 8003823C and
800383E8. Region 0x390 advances and reverses around a player motion
sequence. At the end the halfword written to region 0x54 comes from
0x391. The 0x3C-stride records through 802E729C use a different base
from the trigger words at 801114F4. Both clone return values are
discarded. The first draft had 26 edits. Assigning the stream word
address to the offset local before fetching the word reproduces the
extra base read when the displacement is zero, without volatile or
fixed registers.

```sh
python3 tools/workbench.py check overlay_earth 802F36C0 802F3B14 src/n64/overlays/earth/earth_mechanisms.c --dir build/check-802F36C0
```

## 802EFBE4–802EFFA8 · 964 bytes

The original census labels this `after_return` because the direct call
crosses the resident/overlay boundary. Independent entry evidence follows
the Earth loader. In `pad_menus.c`, 80078A18 clears 802E72C8 when loading
a saved stage before cloning 80016080. The stage transition in 80035FC0
also clears it before invoking that dispatcher. Case 3 in 80016080
selects 8000E800. Its fresh path loads file 9C at 802ECE30 via 8000E934
and calls 802EFBE4 at 8000ED7C. This proves a scoped entry without
assuming every restart reloads the bank. The range ends immediately
before the maintained Earth pickup reset. The clone at 802EFF8C feeds
the matching pickup manager the Earth table at ROM E1284.

The same 0x48/0xB8/0x3C record strides occur in `earth_pillar.c`. The eight
lift launches set controller +714 before each clone. Preserve the
difficulty-dependent count of 23 or 20. The reset loop in `stage_reset.c`
visits all 23. None of the clone returns is dereferenced. Signed loads
of the difficulty and Earth flag accounted for two differing words.
Multiplication by 512 and a signed-byte local view reproduce both loads.

```sh
python3 tools/workbench.py check overlay_earth 802EFBE4 802EFFA8 src/n64/overlays/earth/earth_setup.c --dir build/check-802EFBE4
```
