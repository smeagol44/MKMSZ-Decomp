"""Bounded paired tests with independent arithmetic oracles and synthetic tables."""

import argparse
import struct

from unicorn.mips_const import (
    UC_MIPS_REG_A0,
    UC_MIPS_REG_A1,
    UC_MIPS_REG_PC,
    UC_MIPS_REG_RA,
    UC_MIPS_REG_SP,
    UC_MIPS_REG_V0,
)

from behavior import EMPTY, Machine, RETURN
from layout import read_rom, require
from ports import load_ps

# Top, bottom, left and right. Each pair has a pixel and a fixed8 variant.
EDGES = (
    (0x8003147C, 0x8004367C),
    (0x80031494, 0x80043694),
    (0x800314AC, 0x800436B0),
    (0x800314CC, 0x800436D0),
    (0x800314F0, 0x800436F8),
    (0x80031508, 0x80043710),
    (0x80031520, 0x8004372C),
    (0x80031540, 0x8004374C),
)
PUNCT = {32: 0x3D2, 44: 0x3F6, 45: 0x401, 46: 0x3F7, 39: 0x403, 63: 0x3F8}


def call(m, pc, a, b=0):
    for reg, value in [
        (UC_MIPS_REG_SP, 0x801C0000),
        (UC_MIPS_REG_RA, RETURN),
        (UC_MIPS_REG_A0, a),
        (UC_MIPS_REG_A1, b),
    ]:
        m.cpu.reg_write(reg, value & EMPTY)
    m.cpu.emu_start(pc, RETURN, count=1000)
    require(m.cpu.reg_read(UC_MIPS_REG_PC) == RETURN, hex(pc))
    return m.cpu.reg_read(UC_MIPS_REG_V0)


def bounds(ports):
    count = 0
    for x in (-0x7FFFFFFF, -257, -1, 0, 1, 255, 256, 0x7FFFFFFF):
        y = -x
        for extent in (-32768, -1, 0, 1, 32767):
            for m in ports:
                m.write(0x18002C, (x & EMPTY, y & EMPTY))
                m.write(0x18007C, (0x80181000,))
                m.cpu.mem_write(
                    0x181004, struct.pack(m.fmt + "hhIhh", extent, ~extent, 0, ~extent, extent)
                )
            for i, (n, p) in enumerate(EDGES):
                position, origin, width = (x, ~extent, extent) if i >= 4 else (y, extent, ~extent)
                offset = (width if i & 2 else 0) - origin
                want = (position + 512 * offset if i & 1 else (position >> 8) + offset) & EMPTY
                require(
                    call(ports[0], n, 0x80180000) == call(ports[1], p, 0x80180000) == want,
                    (i, x, extent, want),
                )
                count += 1
    print(count, "paired actor boundary cases passed")


def width(index):
    return (index * 37 + 11 + (index >> 8)) & 255


def text(ports):
    for m, base in zip(ports, (0x2E83F4, 0x129EF0)):
        for i in range(0x500):
            m.cpu.mem_write(base + 16 * i, struct.pack(m.fmt + "H", width(i) << 8 | 0x5A))
    differences = 0
    for c in range(256):
        for spacing in (-2, 0, 5):
            results = []
            for m, pc in zip(ports, (0x80074084, 0x8004AEEC)):
                m.cpu.mem_write(0x180000, bytes([c, 0]))
                ch = c if m.ps or c < 128 else c - 256
                i = PUNCT.get(ch, ch + (0x3BC if 48 <= ch <= 57 else 0x391))
                n = width(i)
                want = 0 if not ch else n if ch == 32 else n - 256 * (n >= 128) + spacing
                result = call(m, pc, 0x80180000, spacing)
                require(result == want & EMPTY, (hex(pc), ch, spacing, n, result))
                results.append(result)
            differences += results[0] != results[1]
    print("768 paired text cases passed,", differences, "distinct results on this fixture")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("rom")
    parser.add_argument("archive")
    args = parser.parse_args()
    ports = [
        Machine(read_rom(args.rom)[0x1000:0xB4FC0], False),
        Machine(load_ps(args.archive)[0], True),
    ]
    bounds(ports)
    text(ports)
