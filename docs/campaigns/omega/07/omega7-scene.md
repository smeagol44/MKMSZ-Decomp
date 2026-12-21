# Omega VII · Alternate scene faces

[8001B1CC–8001B53C](../../../../src/n64/resident/render/scene_faces.c) adds 880 resident bytes.
The adjacent routine returns at 8001B1C4. A fresh 48-byte frame starts
at 8001B1CC. Its single return and delay slot at 8001B534–8001B538
end immediately before the [platform helper](../../../../src/n64/resident/render/platform.c).
The census gives one caller, no open edges and 880 exclusive bytes.

* The [scene walk](../../../../src/n64/resident/render/scene_tree.c) calls at 8001A2DC for object
  flag 0x100 with nonzero alpha. It passes the object, shift, tile
  base and projection payload in a0–a3, ignores the result and
  rewinds the arena. Its other path uses 8001ACF4. There is no
  incoming register dependency beyond the arguments.
* [80002588](../../../../src/n64/resident/render/scene_parser.c) installs the face table and count.
  [8000353C](../../../../src/n64/resident/render/segment_wp_8000353c.c) replaces each corner's
  first halfword with an index and the next two with texture coordinates.
  The emitter steps by 36 bytes per face. It reads the ten-byte projected
  records at +6/+8 for orientation, then +0/+2/+4 for the draw vertices.
  The signed comparison consumes the low word of the cross product.
  [The shared view](../../../../src/n64/include/scene_geometry.h) keeps object +0x39 as
  the low byte of the big-endian flags halfword.
* [Draw setup](../../../../src/n64/resident/render/draw_start.c) installs the 1000-node buffer
  and clears the heads at 802D0E40. The routine writes four header
  fields even on a culled face. It fills a visible quad before testing
  the 999-node limit. The masked bucket insertion follows
  [80017E80](../../../../src/n64/resident/render/segment_wp_80017e80.c), including the texture
  reload. [8001EC20](../../../../src/n64/resident/render/draw_buckets.c) consumes these lists.
* GCC 2.7.2 -O2 -g reproduces the two pre-multiply gaps. Emitting
  the X edges in face order and loading the preceding depth with the
  next corner's X restores scheduling without fixed registers. The
  stack color window preserves the frame size. Only RGB is accessed.

## Shift evidence

8001A2CC loads the second argument directly from 8009F718. The boot
word is 4. Across mapped CPU regions the only four direct writes are
8000FF4C (2), 800160C0 (4), 80016BDC (4) and 80016D34 (4). Each uses
a constant in v0 and an 800A high half in at. Neither the caller nor
callee derives this count from asset data. The adjacent address taken
at 8001EC90 is the 8009F708 dispatch table, used for reads. No raw
pointer to the shift word occurs in the ROM. This is a static argument
for stock state, with no claim about arbitrary memory corruption.

Reproduce the direct-reference check and both complete units with
the research dependencies and the original ROM.

```sh
PYTHONPATH=tools python3 - "$ROM" <<'PY'
from sys import argv
from layout import layout, read_rom
from workbench import goal
rom = read_rom(argv[1])
assert goal(rom, 'global', 0x8009F718, 0x8009F71C) == bytes.fromhex('00000004')
assert bytes.fromhex('8009f718') not in rom
for r in layout()[0]:
    if r.role != 'cpu':
        continue
    for i in range(r.start, r.end, 4):
        if 0xF718 <= int.from_bytes(rom[i+2:i+4], 'big') <= 0xF71B:
            print(r.name, hex(r.vma + i - r.start), rom[i-8:i+4].hex(' ', 4))
PY
python3 tools/trial.py "$ROM" scene_tree scene_faces
```
