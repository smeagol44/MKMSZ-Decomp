"""Run paired projection, projectile and controller tests on stock executable code."""
import argparse
from itertools import product
import struct

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_A0, UC_MIPS_REG_PC, UC_MIPS_REG_RA

from layout import read_rom, require
from ports import load_ps
from traces.actors.trace_resident_pairs import ACTOR, CTRL, DATA, K0, MASK, OTHER, call, machine


def half(m, addr, value):
    m.cpu.mem_write(addr, struct.pack(m.fmt + "H", value & 0xFFFF))


def projectiles(m):
    find, screen, test, base = (
        ((0x8007284C, 0x800728A0), (0x80075CB4, 0x80075DA4), (0x80075ED8, 0x80075F0C), 0x300)
        if m.ps else
        ((0x80049E10, 0x80049E60), (0x8004CF80, 0x8004D05C), (0x8004D18C, 0x8004D1B4), 0x600))
    m.write(0xD7E94 if m.ps else 0x111EAC, [K0 + CTRL])
    m.write(CTRL, [K0 + OTHER])
    m.write(OTHER, [0])
    for tag, kind in product((1, 2, 3), (0x700, 0x701, 0x800, 0x801)):
        wanted = 0x800 if tag == 2 else 0x700
        half(m, ACTOR + 0x72, tag)
        half(m, CTRL + base + 0xD8, wanted)
        half(m, OTHER + base + 0xD8, kind)
        require(call(m, *find) == (0x8000 if kind == wanted else 0x4000), "exclude self")

    m.write(CTRL + base + 0x40, [K0 + OTHER])
    for bits in (0, 4, 0xFFFB, 0xFFFF):
        half(m, OTHER + base + 0xBE, bits)
        require(call(m, *test) == (0x8000 if bits & 4 else 0x4000), "linked flags")

    m.write(ACTOR + 0x7C, [K0 + DATA])
    half(m, DATA + 4, 17)
    half(m, DATA + 12, -3)
    for origin, width, flags, velocity in product((-19, 11), (-4, 5), (0, 2), (-1, 0, 1)):
        m.write(ACTOR + 0x64, [flags])
        m.write(ACTOR + 0x14, [velocity & MASK])
        half(m, ACTOR + 0x84, width)
        half(m, 0xD81FE if m.ps else 0x2909A4, origin)
        m.write(0xAC18C if m.ps else 0x9A944, [-origin & MASK])
        if flags:
            threshold = origin - 360 - 20 if velocity < 0 else origin + 360 - 3
            shift = 8
        else:
            threshold = origin - width if velocity < 0 else origin + 319
            shift = 16
        for delta in (-1, 0, 1):
            m.write(ACTOR + 0x2C, [(((threshold + delta) << shift) + 255) & MASK])
            inside = delta >= bool(flags) if velocity < 0 else delta <= 0
            got = call(m, *screen, K0 + ACTOR)
            require(got == (0x8000 if inside else 0x4000), (origin, width, flags, velocity, delta))


def signed(n):
    return (n + 2**31) % 2**32 - 2**31


def vectors(m):
    frame = (0x8003452C, 0x8003478C) if m.ps else (0x80024878, 0x80024B00)
    matrix = (4096, -2, 7, 1, -4096, 51, -32768, -32768, -32768)
    offsets = (0x7FFFFFFF, 1, -4)
    m.cpu.mem_write(DATA, struct.pack(m.fmt + "9h2x3i", *matrix, *offsets))

    def dot(row, parts):
        return signed(sum(c * n for c, n in zip(row, parts))) >> 12

    cases = ((1, -1, 0), (65535, -65535, 65536), (65537, -65537, -32769),
             (-32768,) * 3, (-2**31,) * 3, (2**31 - 1,) * 3)
    for values, dest in product(cases, (ACTOR, OTHER)):
        low = [(v + 32768) % 65536 - 32768 for v in values]
        high = [int(v / 65536) for v in values]
        expected = []
        for i, offset in enumerate(offsets):
            row = matrix[3*i:3*i + 3]
            expected.append(((dot(row, high) << 16) + dot(row, low) + offset) & MASK)
        m.write(dest - 4, [99] * 5)
        m.write(ACTOR, [v & MASK for v in values])
        call(m, *frame, K0 + DATA, K0 + ACTOR, K0 + dest)
        require(m.read(dest - 4, 5) == (99, *expected, 99), (dest, values))


def projections(m):
    value, xcheck, ycheck, end = (
        ((0x80037CA0, 0x80037CC4), 0x80037CE8, 0x80037D78, 0x80037E08) if m.ps else
        ((0x80027E60, 0x80027E90), 0x80027EC0, 0x80027F3C, 0x80027FB8))
    base = (13, -9)
    m.write(DATA, [n & MASK for n in base])
    args = K0 + DATA, K0 + DATA + 8
    for factor, offset in product((0, 2047, 2048, 4097, -2047, -2048, -4097, MASK >> 1),
                                  (-3, -1, 0, 1, 3, 2**31)):
        m.write(DATA + 8, [-factor & MASK, factor & MASK])
        raw = (signed(offset * factor) >> 12) + base[1]
        require(call(m, *value, *args, base[0] + offset) == raw & MASK, "projection")
        for i, bounds in enumerate(((xcheck, ycheck), (ycheck, end))):
            p = signed(abs(offset) * (-factor if i else factor))
            extra = (1 if p > 0 else -1) if abs(p) % 4096 >= 2048 else 0
            point = (p >> 12) + extra + base[1 - i]
            for lo, hi in ((point, point), (point + 1, point + 2), (point - 1, point - 1)):
                m.write(0x1C0010, [hi & MASK])
                result = call(m, *bounds, *args, base[i] + offset, lo)
                require(result == (lo <= point <= hi), (i, factor, offset, lo, hi))


def corners(m):
    frame = (0x80037F84, 0x80038028) if m.ps else (0x80028084, 0x80028128)
    for dx, dy, u, v in product((-1, 1), (-1, 1), (0, 1, 250, 255), (0, 1, 250, 255)):
        image = bytearray(b"\x5a" * 64)
        struct.pack_into(m.fmt + "2h", image, 8, 0, 0)
        struct.pack_into(m.fmt + "2h", image, 44, dx, dy)
        m.cpu.mem_write(DATA, bytes(image))
        m.write(0x1C0010, [5])
        call(m, *frame, K0 + DATA, u, v, 6)
        x, y = u - (dx < 0), v - (dy < 0)
        right = x + 6 - (x + 6 >= 256)
        bottom = y + 5 - (y + 5 >= 256)
        for i in range(4):
            image[12 + i * 12] = (right if i & 1 else max(x, 0)) & 255
            image[13 + i * 12] = (bottom if i & 2 else max(y, 0)) & 255
        require(m.cpu.mem_read(DATA, 64) == image, (dx, dy, u, v))


def step(m):
    body, wait, finish, offset = (
        ((0x80056BF8, 0x80056CB8), 0x800389B8, 0x800386F8, 0x3F4) if m.ps else
        ((0x8003ACB0, 0x8003AD68), 0x80028794, 0x80028564, 0x6F4))
    target = OTHER + offset + 8

    def record(cpu, pc, size, data):
        require(m.read(DATA, 1) == (int(pc == wait),), "completion flag")
        if pc == wait:
            require(cpu.reg_read(UC_MIPS_REG_A0) == 2, "duration")
        events.append(signed(m.read(target, 1)[0]) if pc == wait else None)
        cpu.reg_write(UC_MIPS_REG_PC, cpu.reg_read(UC_MIPS_REG_RA))

    for pc in (wait, finish):
        m.cpu.hook_add(UC_HOOK_CODE, record, begin=pc, end=pc)
    for start, stride, want in ((-1, 2, [1, 3, 5]), (7, 2, []), (14, 2, [12, 10]), (11, 8, [3, 11])):
        events = []
        m.write(CTRL + offset, [K0 + OTHER, 10, 5, stride, K0 + DATA])
        m.write(target, [start & MASK])
        m.write(DATA, [1])
        call(m, *body)
        require(events == want + [None], (start, stride, events))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    parser.add_argument("archive")
    args = parser.parse_args()
    rom, exe = read_rom(args.rom), load_ps(args.archive)[0]
    for ps in (False, True):
        for check in (projectiles, vectors, projections, corners, step):
            check(machine(rom, exe, ps))
        print("PS1" if ps else "N64", "9 resident projection, projectile and step entries passed")
