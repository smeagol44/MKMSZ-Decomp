# Omega · Earth transition actions

## Incoming actions

Both entries have one closed, unshared range in the b2a03e3 census.
The following chain establishes their Earth identity independently of
the shared overlay address. On a fresh load the resident 8000E800 sets
stage 3, loads file 9C and supplies decoded package 33 hex to 80002DA8.
Its count and first texture are used by 80037CD0, called by Earth
802EFBE4. The slots form two consecutive groups. Group 1, indexed
from zero, selects the row at 802F59AC, whose first word points to
802F4AA4. This process calls install_action at 802F4EC4 for records
30 and 51 and at 802F4F18 for records 45 and 46. All four IDs occur
in the signed halfword list at 802F597C scanned by 802F49D4.

The package walk below uses the authenticated stock image and keeps
decoded bytes in memory. The input starts at ROM 31D6B0 in
`config/files.tsv`. Both groups use packed 64-wide textures and have
payloads divisible by four. The first group has ten entries with slot
154, the second six with slot 180. The second starts at decoded offset
287C hex and ends exactly at 88C4 hex. See `docs/campaigns/tasks/task11.md` for the
producer's trailing arena read.

```sh
PYTHONPATH=tools python3 - <<'PY'
from pathlib import Path
import struct
from packages import decode

rom = Path('baserom.z64').read_bytes()
data = decode(rom[0x31D6B0:0x320BD0])[0]
assert struct.unpack_from('>I', data)[0] == 16
pos = 4
for i in range(16):
    mode, w, h, slot = struct.unpack_from('>Ihhh', data, pos)
    assert (mode, w, h, slot) == ((1, 64, 32, 154) if i < 10 else (1, 64, 128, 180))
    if i == 10:
        assert pos == 0x287C
    pos += 12 + (w >> 1) * h
assert pos == len(data) == 0x88C4
assert struct.unpack_from('>I', rom, 0xE170C)[0] == 0x802F4AA4
PY
```

## 802F3C74–802F3F6C · 760 bytes

The opening loop matches the signed velocity and crossing logic in
802F42A0. A nonzero target Y takes the path using floor record 20.
The test of record 51 can then exit early, leaving 802F5E2C set.
Otherwise execution continues through the path using record 13.
Keeping the early return in source reproduces the two actor loads
before the common call. The trigger window and the 0xB8-byte records
use the shared views in `trigger_switch.h`.

## 802F4010–802F42A0 · 656 bytes

The same crossing logic precedes a signed X test. Below -0x3BF00,
remove type 0x53 and restart the two 802F071C processes with delays
0 and 60. Both paths write -0x2FE00 to 802F5E30 and eventually launch
802F2038 with the table at 802F5BF4. No clone return is accessed.
The intervening 802F3F6C range is excluded.

```sh
python3 tools/workbench.py check overlay_earth 802F3C74 802F3F6C src/n64/overlays/earth/earth_omega_802f3c74.c --dir build/check-802F3C74
python3 tools/workbench.py check overlay_earth 802F4010 802F42A0 src/n64/overlays/earth/earth_omega_802f4010.c --dir build/check-802F4010
```
