"""Cross-check the uncalled view helpers against two stock raw quads in the live emitter."""
import argparse
import struct

from unicorn.mips_const import UC_MIPS_REG_SP

from engine_contracts import Probe, FREE_ACTOR, CURRENT, phys
from layout import read_rom, require
from workpkg import tail_references

ACTOR, CTRL, DRAW, TILE = 0x80302000, 0x80308000, 0x80310000, 0x80312000
SP, OUT = 0x80190000, 0x80318000
CURSOR, COUNT = 0x802C1BB8, 0x802E8234
IDENTITY = (4096, 0, 0, 0, 4096, 0, 0, 0, 4096)
TURN = (2896, 0, 2896, 0, 4096, 0, -2896, 0, 2896)
MIXED = (3000, 222, -1654, 123, 3990, 225, 1310, -148, 3221)


def unpack(p, address, fmt):
    return struct.unpack(fmt, p.cpu.mem_read(phys(address), struct.calcsize(fmt)))


def standalone(p, face):
    # Simulate the two stack arguments of the six-argument helper.
    p.put(SP + 16, OUT + 16)
    p.put(SP + 20, OUT + 32)
    p.fill(OUT, 64, 0xCF)
    p.run(0x8001780C, args=(face, face + 8, face + 16, OUT))
    reject = p.run(0x80017DBC, args=(OUT, OUT + 16, OUT + 32))[0]
    require(reject in (0, 1), "winding result")
    points = []
    for index in range(3):
        x, y, z = unpack(p, OUT + 16 * index, ">fff")
        require(z >= 1, "near clamp")
        points.append(tuple(int(n) & 0xFFFF for n in (x, y, z)))
    p.run(0x80017C84, args=(face + 24, OUT + 48))
    points.append(unpack(p, OUT + 48, ">3H"))
    return None if reject else points


def exercise(rom, y, z, matrix=IDENTITY, mode=0, limit=0, tiled=False):
    p = Probe(rom)
    p.put(CURRENT, CTRL)
    p.put(0x802E73DC, 0x80300000)
    p.put(FREE_ACTOR, ACTOR)
    p.put(0x802909E8, 80)
    for offset, value in ((0x6F8, y << 8), (0x6FC, z << 8), (0x704, 17), (0x708, 33), (0x70C, 90)):
        p.put(CTRL + offset, value & 0xFFFFFFFF)
    # Build through the real allocator and the stack model publication.
    p.run(0x80060E68, 0x800610B4, stubs={0x8001C528: 130})
    model = p.get(ACTOR + 0x98)
    require(model == p.reg(UC_MIPS_REG_SP) + 16 and p.get(ACTOR + 0x8C) == 0x00800000, "raw actor")
    n, faces, colors = unpack(p, model, ">III")
    require(n == 2, "face count")
    for i in range(n):
        require((p.get(faces + i*36 + 6, 2), p.get(faces + i*36 + 14, 2)) == (600, 2), "texture and palette")
    # Keep the builder's stack live. Use a different stack for drawing.
    p.reg(UC_MIPS_REG_SP, SP)
    p.put(CURSOR, DRAW)
    p.put(COUNT, limit)
    p.put(0x802C1A08, 0x43800000)
    p.put(0x802E83F0 + 600*16, mode << 5, 2)
    p.cpu.mem_write(0x9A930, struct.pack(">9h", *matrix))
    p.run(0x80019114, args=(ACTOR,))
    if abs(y) > 8500:
        require(p.get(CURSOR) == DRAW and p.get(COUNT) == limit, "range gate")
        return 0
    if tiled:
        # Only the direct path has a proved caller. Reuse the installed matrix
        # and change the synthetic selector to exercise the alternate path.
        p.put(CURSOR, DRAW)
        p.put(COUNT, limit)
        p.fill(0x802D0E40, 1024 * 88, 0)
        p.fill(DRAW, 176, 0xCC)
        for i in range(n):
            p.put(faces + i*36 + 6, 0x803, 2)
        p.put(TILE + 4 + 3*8 + 2, 600, 2)
        p.run(0x80019228, args=(model, 6, TILE))
    used = 0
    for i in range(n):
        face = faces + 36*i
        projected = standalone(p, face)
        if projected is None or limit + used >= 999:
            continue
        node = DRAW + used*88
        require(p.get(node + 4) == (TILE if tiled else 0), "tile base")
        require(unpack(p, node + 72, ">4HI") == (0, 0x803 if tiled else 600, 2, 0,
                p.get(0x8009F6F4 + mode*4)), "quad parameters")
        for j, point in enumerate(projected):
            vertex = node + 8 + 16*j
            require(unpack(p, vertex, ">3H") == point, "view triple")
            uv = p.get(face + (22, 30, 32, 34)[j], 2)
            require(unpack(p, vertex + 8, ">2H") == ((uv & 255) << 5, (uv >> 8) << 5), "UV")
            require(p.get(vertex + 12, 3) == p.get(colors + 16*i + 4*j, 3), "color")
            require(p.get(vertex + 15, 1) == p.get(0x8009F704 + mode, 1), "alpha")
        used += 1
    require((p.get(CURSOR), p.get(COUNT)) == (DRAW + used*88, limit + used), "winding or capacity")
    if z == 32767 and matrix == IDENTITY and y == 120:
        require(unpack(p, DRAW + 44, ">h") == (-32689,), "32847 must narrow")
    return used


def main(rom):
    bounds = (0x8001780C, 0x80017C84, 0x80017DBC, 0x80017E70)
    for a, b in zip(bounds, bounds[1:]):
        off = a - 0x7FFFF400
        require(not tail_references(rom, "global", a, b, set(range(off, off + b - a, 4))),
                "review external references")
    for y, expected in ((-120, 0), (0, 0), (120, 2), (8500, 2), (8501, 0)):
        require(exercise(rom, y, 1000) == expected, "identity gate")
    require(exercise(rom, 120, 32767) == 2, "depth narrowing")
    for cap in (998, 999):
        require(exercise(rom, 120, 1000, limit=cap) == 999 - cap, "full list")
    counts = [exercise(rom, 120, z, m, mode, tiled=tiled)
              for z in (-120, 1, 45, 500, 1000) for m in (IDENTITY, TURN, MIXED)
              for mode in range(4) for tiled in (False, True)]
    print(len(counts) + 8, "stock cases including", sum(counts), "matrix-sweep quads and a 32847 depth")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    main(read_rom(parser.parse_args().rom))
