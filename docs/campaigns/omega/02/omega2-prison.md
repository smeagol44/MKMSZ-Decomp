# Prison texture dispatch

This resolves the missing reader in [Task 8C](../../tasks/task8c-handoff.md).
It uses the [Earth group walk](../01/omega-earth-transitions.md) on two
different Prison packages. The findings are static for USA Rev 0.

* The fresh stage-4 path at 8000FF28 loads file 9F at 800100CC,
  registers decoded file 4C through 80002DA8, then calls 802EDBAC
  at 800104A8. This matches the canonical ROM Overlay and Resource
  Map. The [setup](../../../../src/n64/overlays/prison/prison_setup.c) passes offset zero at
  802EDBD4 when the texture count is positive.
* Selectors 5 through 9 also start 802ED5C8. At 802ED638 that
  process clones 8006F9EC, which uses the file 58 data at
  80111EFC. Selector 9 has the package loaded by 8000FF28.
  The other path loads it directly at 8006FB1C. Both register
  that package at 8006FB34 and pass offset two at 8006FB3C.
* The [group reader](../../../../src/n64/resident/render/texture_groups.c) at 80037CD0 uses
  16-byte rows in the stage-4 table. The load into a1 at
  80037F0C indexes 802F23D0 with 16 times the group plus the
  offset in rows. It jumps to the class 15 hex clone call at
  80037FF8. Both packages have exactly one group. Offset zero
  reaches 802F111C and offset two reaches 8006C0D0.
* The count at controller +6E0 and first image at +714 are
  inherited by the clone as established in [Task 13](../../tasks/task13.md).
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
[The process](../../../../src/n64/resident/unclassified/8006/prison_images.c) keeps the 0x20 actor ID path,
including the repeated two-tick waits. The traced setup writes
0x1F at 8006FB74. The alternate case waits for zero Z, starts
sound 12F hex, updates pan each cycle and stops channel 31 hex.
The signed halfword read at controller +654 selects the original
`lh`. The 20-byte StageSound retains the original mask store
before setup. The 0B mask and selected bytes are set by 80064EC8
before any update. The package walk proves the three-frame array
at sp+10 fits before the sound payload at sp+20.

## Camera callback

Prison 802F1D58–802F1E44 is a closed, unshared 236-byte entry with
its sole return immediately before the maintained trigger process.
The latter starts at 802F1E44 and invokes the callback at 802F2010
using slot 7 of 802F26A8. The trigger indices and bit previously
missing from [Task 8C](../../tasks/task8c-handoff.md) are present in geometry
file 4E. The stage-4 setup passes this decoded package to 80002588.
The check below uses the canonical Data Structures and Encodings
geometry table order. Index 7 follows from the first set bit at
position 11 and the dispatcher's initial test of bit 4.

```python
geometry = decode(rom[0x46C1B0:0x46C930])[0]
assert geometry[:4] == bytes.fromhex("00112233")
p = 4
for stride in (60, 184, 184, 60):
    n, = struct.unpack_from(">I", geometry, p)
    base = p + 4
    p = base + n*stride
assert (base, n) == (0x1CD8, 24)
assert [i for i in range(n) if struct.unpack_from(
    ">II", geometry, base + 60*i + 20) == (1, 0x800)] == [20, 21, 22, 23]
assert struct.unpack_from(">I", rom, 0xCA504)[0] == 0x802F1D58
```

The apparent writes to 802F1E40 and 802F1E42 in 8006D204 belong
to the [Bridge actor route](../01/omega-water-banks.md). Its 0x21 test
rejects the Prison actor ID 0x1F set above. This resolves the
bank conflict on the documented path. [The callback](../../../../src/n64/overlays/prison/prison_trigger_zoom.c)
retains the busy flag even on the default return. The integer at
+6F8 is read by the existing 802F1AD0 in the same form. Both
clone results are ignored. The four records establish static entry
evidence without asserting that the player activated any of them.

## Prison gate process

Prison 802F111C–802F1A40 matches 2,340 bytes from the offset-zero
entry above. The 2,288 reachable bytes form a single unshared,
closed range. The jump at 802F1A04 goes back to 802F126C. The
remaining 52 bytes pass the workpkg epilogue check with the
corresponding ten restores, 0xC0 frame release and one return.
No other reference targets the delay word or the detached epilogue.

[The process](../../../../src/n64/overlays/prison/prison_gates.c) uses ten image slots at
sp+10, two halfword contacts at sp+38, a 20-byte StageSound at
sp+40 and one mutable damage halfword at sp+58. The setup call
at 80064EC8 initializes the 0B mask and selected fields before
any update. Moving the three scalar initializers after that call
in C recovers GCC's original argument and spill scheduling.
Keep the repeated mute operations, alternate image advances and
the write through 8002E1FC that can change later damage.
The non-player case outside phase one adds 1000 to the actor's
fixed X before shifting the low word left again. The player case
uses a different expression. Both clone results are ignored.

The two index pairs at 802F26A0 refer to the stage's decoded
0x48-byte scene records. The direct halfword clear at 802F2714
aliases the second of the two indexed flags. The [position
child](../../../../src/n64/overlays/prison/prison_position.c) updates Y only. The first panel
and record 103 have identical X. The window test bounds the first
distance by 2000 so the first pass assigns the nearest index before
it is read. The trigger writes at +654 and +690 are records 27
and 28 of geometry table A. This follows the record layouts in the
canonical Data Structures and Encodings page.

```python
scene = decode(rom[0x420F70:0x4378D0])[0]
assert struct.unpack_from(">II", scene) == (0xAABBCCDD, 375)
ids = struct.unpack_from(">4h", rom, 0xCA4E0)
assert ids == (102, 106, 103, 107)
assert [struct.unpack_from(">iiiHH", scene, 24+i*72+44) for i in ids] == [
    (13568, 204, 0, 5, 0), (14592, 204, 0, 5, 0),
    (13568, 204, -192, 4, 0), (14592, 204, -192, 4, 0),
]
assert [struct.unpack_from(">i", geometry, 8+i*60)[0]
        for i in (27, 28)] == [13440, 14720]
```
