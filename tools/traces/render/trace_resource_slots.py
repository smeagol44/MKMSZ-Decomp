"""Exercise stock resident image/palette allocation and transfer on synthetic data."""
import argparse

from engine_contracts import Probe, STACK
from layout import read_rom, require

FLOOR, TOP = 0x801AE478, 0x800BF2FC
BASE, LIMIT = 0x8034B000, 0x80400000
TEXTURES, POINTERS = 0x802E83F0, 0x800ED940
CACHE, SIZES, HANDLES, BUFFERS = 0x800B7A50, 0x800B75D0, 0x80290600, 0x802E71E0
QUEUE, INDEX = 0x802C11C0, 0x802C16C0
SOURCE, EMPTY = 0x80300000, 0xFFFFFFFF


def reset(rom):
    p = Probe(rom)
    p.put(INDEX, EMPTY)
    p.run(0x8001C98C, count=30000)
    require((p.get(FLOOR), p.get(TOP)) == (BASE, LIMIT), "arena reset")
    return p


def textures(rom):
    p = reset(rom)
    # Two preallocated slots of different formats. The package provides
    # three unused argument words, with the last two above the home area.
    p.put(STACK + 16, 9)
    p.put(STACK + 20, 10)
    p.run(0x8001C250, args=(64, 4, 512, 8))
    p.run(0x8001C0AC, args=(64, 4, 513, 8))
    for slot, storage, offset in ((512, 1, 0), (513, 2, 128)):
        rec = TEXTURES + 16*slot
        require(p.get(POINTERS + 4*slot) == BASE + offset and p.get(rec + 12) == storage << 16,
                "reserved storage")
        got, _, _ = p.run(0x8001C2B4, args=(32, 2))
        require(got == slot and p.get(rec + 8) == (64 << 16 | 4) and p.get(rec + 14, 2) == 1,
                "reuse without refreshing draw dimensions")
    require(p.get(FLOOR) == BASE + 384 and p.get(TOP) == LIMIT, "fixed backing")
    for slot, width, offset in ((514, 33, 64), (515, 1, 96), (516, 1, 128)):
        got, _, _ = p.run(0x8001C2B4, args=(width, 1))
        require(got == slot and p.get(TOP) == LIMIT - offset, "aligned stack")
    for slot, offset in ((515, 128), (516, 64), (514, 0)):
        p.run(0x8001C424, args=(slot,))
        require(p.get(TOP) == LIMIT - offset, "out-of-order release")
    p.put(FLOOR, LIMIT-31)
    require(p.run(0x8001C2B4, args=(1, 1))[0] == EMPTY and p.get(TOP) == LIMIT, "floor rejection")


def palettes(rom):
    p = reset(rom)
    p.run(0x8001C4E8)
    p.put(0x8009A5E0, 1)  # package mode honors a short palette
    p.put(SOURCE, 0x001F03E0)
    p.put(SOURCE + 4, 0x7C000000)
    handle, slot = 0x140, 0xC0
    entry, cache = HANDLES + 8*handle, CACHE + 8*slot
    got, _, _ = p.run(0x8001C528, args=(SOURCE, 4, 0))
    require(got == handle and p.get(entry) == (slot << 16 | slot), "handle fields")
    require(p.get(BUFFERS + 4*handle) == BASE and p.get(FLOOR) == BASE+8, "backing")
    require(p.get(BASE, 8) == 0xF80107C1003F0000 and p.get(INDEX) == EMPTY, "color conversion")
    p.put(SOURCE, 0)
    got, _, _ = p.run(0x8001C528, args=(SOURCE, 2, 1))
    require(got == handle and p.get(BASE) == 0xF80107C1 and p.get(cache) == SOURCE
            and p.get(cache+4) == (2 << 16 | handle), "same address, changed contents and length")
    p.run(0x8001C64C, args=(handle,))
    require(p.get(cache+4, 2) == 1 and p.get(entry+2, 2) == slot, "shared release")
    p.run(0x8001C64C, args=(handle,))
    require(p.get(cache) == 0 and p.get(SIZES + 2*slot, 2) == 0 and p.get(entry+2, 2) == 0xFFFF,
            "last release")
    require(p.get(BUFFERS + 4*handle) == BASE, "release retained backing")
    p.run(0x8001C6D0, args=(SOURCE, 4, 0x100, 0))
    p.run(0x8001C8D0, count=30000)
    require(p.get(HANDLES + 8*0x100 + 2, 2) == 0x80 and p.get(SIZES + 2*0x80, 2) == 512,
            "preserved handle class")


def uploads(rom):
    p = reset(rom)
    p.put(SOURCE, 0x12345678)
    p.run(0x8001C110, args=(SOURCE, 4, 2, 8))
    p.run(0x8001BF70, args=(SOURCE, 2, 2, 9))
    require(p.get(BASE) == 0x21436587 and p.get(BASE+8) == 0x12345678,
            "packed nibble order and unpacked bytes")
    # Synthetic alias between a palette and a texture. Competing entries
    # have different kinds and slots but the same destination address.
    p.put(0x802E73E0 + 4*3, BASE+8)
    p.put(STACK + 16, 0)
    p.run(0x8001D6EC, args=(2, SOURCE, 3, 2))
    p.put(STACK + 16, 2)
    p.run(0x8001D6EC, args=(1, SOURCE, 9, 2))
    require(p.get(INDEX) == 1 and p.get(QUEUE+20+16) == 2, "stack height argument")
    p.run(0x8001D7F0, args=(0,))
    require(p.get(INDEX) == EMPTY and p.get(QUEUE+4) == 3 and p.get(BASE+8) == 0x12345678,
            "newest destination wins")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    textures(rom)
    palettes(rom)
    uploads(rom)
    print("Texture reuse, arena bounds, palette lifetime and upload ordering passed.")
