# Omega · Wind push action

Wind 802F4BF8–802F4E2C adds 564 matching bytes. The b2a03e3 census
lists this as an after-return entry since the direct call crosses from
resident code into the shared stage window. There is a single range
without shared bytes or open edges. The maintained wrapper 8000C450
calls **802F4BF8** directly at 8000C458 with no arguments. The following
evidence identifies the Wind bank.

## Static caller chain

* In 8000F004, selector 9 forces the stage 1 load even with 802E72C8
  already set. The loader call at 8000F164 brings file 0xA2 to 802ECE30.
  The entry call is at 8000F684. The Wind launcher at 802ED4F0 selects
  802ED7A0, then 802ED890 clones 80071B20 with kind 8 in the inherited
  word at +0x6FC. That child reads the word at 80071B8C and calls
  8002FCDC at 80071BE4, which stores kind in actor +0x78. See
  [encounter setup](omega-wind-encounter.md) and character_spawn.c.
* The controller's zero stream selects the 800039AC restart at
  80071F14. Its chain continues via 80003A3C, 80003ACC and 80003B54.
  The latter can enter the decision at 80003E68 by the call at
  80003E4C. A horizontal distance of 140–299 whole units selects
  80004288 via the restart at 80004108. The load at 800042D0 indexes
  800A34C8 by actor +0x78. Slot 8 at 800A34E8 gives 800A33A8.
  On an accepted decision, the call at 80004304 passes that table to
  80007914. The low halfword of its count is five. The one-based
  draw by 80015F80 can select slot 1 at 800A33AC, which contains
  8000C450. The indirect call is at 80007940.
* A separate decision in 80008EC4 can also call that wrapper at
  80008F84 or 800093F4. Both load the slot indexed by actor +0x78
  from 8009A73C. Index 8 at 8009A75C likewise contains 8000C450.
  These are conditional stock table routes. No runtime execution or
  particular random result is asserted.
* Of the mapped CPU banks only Wind and Earth include 802F4BF8.
  Earth is in the middle of the 802F4AA4–802F5148 range, using a
  live v0 and calling out before saving the return address. Wind
  establishes its own 0x30 frame and reloads the current actor.
  It calls the maintained Wind velocity helper 802F4BB4 with a pointer
  to its initialized signed impulse. Both adjacent ranges are maintained
  Wind functions. The return and delay slot close the range at 802F4E2C.

The related Wind action 802F5290 uses a different timing helper and
conditionally skips the opening animation steps. This version always
plays them and waits directly. It preserves the 0x4000 retry test and
the separate 0x8000 exit.

```sh
make census
python3 tools/workbench.py check overlay_wind 802F4BF8 802F4E2C src/n64/overlays/wind/wind_push.c
PYTHONPATH=tools python3 - <<'PY'
import struct
from workbench import ROM_ENV, goal, layout, read_rom

rom = read_rom(ROM_ENV)
def word(address):
    return struct.unpack_from('>I', rom, address - 0x80000000 + 0xC00)[0]

table = word(0x800A34C8 + 4 * 8)
assert table == 0x800A33A8 and (word(table) & 0xffff) == 5
assert word(table + 4) == word(0x8009A73C + 4 * 8) == 0x8000C450
assert word(0x8000C458) >> 26 == 3
assert 0x80000000 | ((word(0x8000C458) & 0x3FFFFFF) << 2) == 0x802F4BF8
for r in layout()[0]:
    if r.role == 'cpu' and r.vma <= 0x802F4BF8 < r.vma + r.end - r.start:
        print(r.name)
PY
```
