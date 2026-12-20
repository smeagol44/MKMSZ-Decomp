"""Check stock matrix boundaries and conversions with synthetic inputs."""
import argparse
import math
import struct

from unicorn.mips_const import UC_MIPS_REG_F0, UC_MIPS_REG_F12

from census import signed, transfer, unpack
from engine_contracts import Probe, STACK
from external_sdk import catalog
from layout import BASE, layout, read_rom, require

FLOAT, PACKED, RESULT = 0x80300000, 0x80300100, 0x80300200


def boundaries(rom):
    # The two functions without known callers lie between directly called
    # neighbors. Check incoming transfers and materialized addresses too.
    def interior(value):
        return 0x80089E50 <= value < 0x80089F9C or 0x8008A038 <= value < 0x8008A0E0

    hits = {4 * i: v for i, (v,) in enumerate(struct.iter_unpack(">I", rom)) if interior(v)}
    require(hits == {0x373FCC: 0x8008A0B2, 0x39526C: 0x8008A064}, "unexpected raw pointer")
    regions = layout()[0]
    for address, name in ((0x373FCC, "file_39"), (0x39526C, "file_3f")):
        require(any(r.role == "binary" and r.name == name and r.start <= address < r.end
                    for r in regions), "unexpected pointer owner")
    for r in catalog():
        start = int(r["start"], 16)
        require(start >= 0x8008A3C0 or start + int(r["size"]) <= 0x80089BD0, "SDK overlap")
    for r in regions:
        if r.role != "cpu":
            continue
        resident = r.name == "global"
        code = unpack(rom, 0x1000 if resident else r.start, r.end, 0x80000400 if resident else BASE)
        for pc, word in code.items():
            if interior(pc):
                continue
            edge = transfer(pc, word)
            require(not edge or not edge[1] or not interior(edge[1]), "incoming matrix edge")
            if word >> 26 != 15 or word & 65535 not in (0x8008, 0x8009):
                continue
            register = word >> 16 & 31
            for step in range(4, 129, 4):
                low = code.get(pc + step, 0)
                if low >> 21 & 31 == register and low >> 26 in (9, 13):
                    address = ((word & 65535) << 16) + (signed(low) if low >> 26 == 9 else low & 65535)
                    require(not interior(address), "unexpected matrix address")


def f32(value):
    return struct.unpack(">I", struct.pack(">f", value))[0]


def matrix_checks(p):
    def read(address):
        return [p.get(address + 4 * i) for i in range(16)]

    def pack_and_check():
        p.run(0x80089FA0, args=(FLOAT, PACKED))
        expected = [int(struct.unpack(">f", v.to_bytes(4, "big"))[0] * 65536) for v in read(FLOAT)]
        upper = [(x >> 16 & 65535) << 16 | (y >> 16 & 65535) for x, y in zip(expected[::2], expected[1::2])]
        lower = [(x & 65535) << 16 | (y & 65535) for x, y in zip(expected[::2], expected[1::2])]
        require(read(PACKED) == upper + lower, "integer and fraction planes")
        p.run(0x8008A038, args=(RESULT, PACKED))
        require(read(RESULT) == [f32(x / 65536) for x in expected], "inverse conversion")

    p.fill(FLOAT, 64, 0xA5)
    p.run(0x8008A0E0, args=(FLOAT,))
    require(read(FLOAT) == [f32(int(i % 5 == 0)) for i in range(16)], "identity")
    pack_and_check()
    p.run(0x8008A130, args=(RESULT,))
    require(read(RESULT) == read(PACKED), "inline identity")
    for i in range(16):
        p.put(FLOAT + 4 * i, f32((-1) ** i * (i + 0.25)))
    pack_and_check()

    for params in ((-160, 160, -120, 120, 256, 32767, 1), (-40, 80, -35, 15, 10, 180, 0.5)):
        left, right, bottom, top, near, far, scale = params
        expected = [2 * near / (right - left), 0, 0, 0, 0, 2 * near / (top - bottom), 0, 0,
                    (right + left) / (right - left), (top + bottom) / (top - bottom),
                    -(far + near) / (far - near), -1, 0, 0, -2 * far * near / (far - near), 0]
        for i, value in enumerate(params[3:]):
            p.put(STACK + 16 + 4 * i, f32(value))
        args = tuple(map(f32, params[:3]))
        p.run(0x80089D20, args=(FLOAT, *args))
        require(read(FLOAT) == [f32(x * scale) for x in expected], "frustum")
        pack_and_check()
        p.run(0x80089E50, args=(RESULT, *args))
        require(read(RESULT) == read(PACKED), "inline frustum")


def angle_checks(p):
    def floating(word):
        return struct.unpack(">f", word.to_bytes(4, "big"))[0]

    for pc, function, wrappers in ((0x80089BD0, math.cos, (0x800713E8, 0x80071440)),
                                    (0x8008A220, math.sin, (0x800712E4, 0x8007133C))):
        for angle in (-7.5, -1.5, -0.25, -0.0, 0.0, 0.00001, 0.75, 1.5, math.pi, 1000):
            value = f32(angle)
            p.reg(UC_MIPS_REG_F12, value)
            p.run(pc)
            result = floating(p.reg(UC_MIPS_REG_F0))
            require(abs(result - function(floating(value))) < 0.000001, "angle approximation")
        for value, expected in ((0x4D800000, 0), (0xCD800000, 0), (0x7FC00000, 0x7F810000)):
            p.reg(UC_MIPS_REG_F12, value)
            p.run(pc)
            require(p.reg(UC_MIPS_REG_F0) == expected, "out of range or unordered angle")
        for angle in (-1024, 0, 512, 1024, 2048, 4096):
            first, second = (p.run(wrapper, args=(angle & 0xFFFFFFFF,))[0] for wrapper in wrappers)
            actual = first if first < 0x80000000 else first - 0x100000000
            require(first == second and abs(actual - function(angle * math.pi / 2048) * 4096) < 2,
                    "Q12 angle wrappers")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    boundaries(rom)
    p = Probe(rom)
    matrix_checks(p)
    angle_checks(p)
    print("Stock matrix range, identity, frusta, packing, inverse and angles passed")
