# Prison texture dispatch

This resolves the missing reader in [Task 8C](task8c-handoff.md).
It uses the [Earth group walk](omega-earth-transitions.md) on two
different Prison packages. The findings are static for USA Rev 0.

* The fresh stage-4 path at 8000FF28 loads file 9F at 800100CC,
  registers decoded file 4C through 80002DA8, then calls 802EDBAC
  at 800104A8. This matches the canonical ROM Overlay and Resource
  Map. The [setup](../src/prison_setup.c) passes offset zero at
  802EDBD4 when the texture count is positive.
* Selectors 5 through 9 also start 802ED5C8. At 802ED638 that
  process clones 8006F9EC, which uses the file 58 data at
  80111EFC. Selector 9 has the package loaded by 8000FF28.
  The other path loads it directly at 8006FB1C. Both register
  that package at 8006FB34 and pass offset two at 8006FB3C.
* The [group reader](../src/texture_groups.c) at 80037CD0 uses
  16-byte rows in the stage-4 table. The load into a1 at
  80037F0C indexes 802F23D0 with 16 times the group plus the
  offset in rows. It jumps to the class 15 hex clone call at
  80037FF8. Both packages have exactly one group. Offset zero
  reaches 802F111C and offset two reaches 8006C0D0.
* The count at controller +6E0 and first image at +714 are
  inherited by the clone as established in [Task 13](task13.md).
  The following check applies the advancing rules of both
  80037CD0 and 80038048. The latter receives space for exactly
  ten and three pointers respectively.

```python
from layout import read_rom
from packages import decode
import struct

rom = read_rom("baserom.z64")
for a, b, count, header, row, entry in [
    (0x437DC0, 0x43D220, 10, (1, 84, 64, 150), 0, 0x802F111C),
    (0x4CAF70, 0x4CF400, 3, (0, 110, 111, 234), 2, 0x8006C0D0),
]:
    data = decode(rom[a:b])[0]
    assert int.from_bytes(data[:4], "big") == count
    p = 4
    for _ in range(count):
        assert struct.unpack_from(">Ihhh", data, p) == header
        mode, w, h, slot = header
        size = (w >> mode) * h
        assert bool(size & (1 if mode else 3)) == bool(size & 3)
        p += 12 + (size & ~1) + (2 if size & 3 else 0)
    assert p == len(data)
    assert struct.unpack_from(">I", rom, 0xCA210 + 16*row)[0] == entry
```

## Resident process

8006C0D0–8006C27C has a single closed, unshared 428-byte extent.
[The process](../src/prison_images.c) keeps the 0x20 actor ID path,
including the repeated two-tick waits. The traced setup writes
0x1F at 8006FB74. The alternate case waits for zero Z, starts
sound 12F hex, updates pan each cycle and stops channel 31 hex.
The signed halfword read at controller +654 selects the original
`lh`. The 20-byte StageSound retains the original mask store
before setup. The 0B mask and selected bytes are set by 80064EC8
before any update. The package walk proves the three-frame array
at sp+10 fits before the sound payload at sp+20.
