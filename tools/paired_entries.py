"""Exercise two independently compiled resident ranges in synthetic caller frames.

Starts are supplied. This checks their contracts, not live reachability.
"""
import argparse
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.mips_const import (UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_PC,
                                UC_MIPS_REG_RA, UC_MIPS_REG_S0, UC_MIPS_REG_SP,
                                UC_MIPS_REG_V0)

from behavior import Machine, RETURN
from layout import read_rom, require
from ports import load_ps

ARG0, ARG1 = 0x180000, 0x181000


def call(m, start, end):
    cpu = m.cpu
    # Require complete frames in both executables before exercising the body.
    jr_ra = 0x03E00008
    require(m.read((start & 0xFFFFFF) - 8, 1)[0] == jr_ra, "preceding epilogue")
    require(m.read((end & 0xFFFFFF) - 8, 1)[0] == jr_ra, "own epilogue")
    cpu.reg_write(UC_MIPS_REG_A0, 0x80000000 | ARG0)
    cpu.reg_write(UC_MIPS_REG_A1, 0x80000000 | ARG1)
    cpu.reg_write(UC_MIPS_REG_RA, RETURN)
    saved = {UC_MIPS_REG_SP: 0x801C0000, **{UC_MIPS_REG_S0 + i: 0xACE0 + i for i in range(8)}}
    for reg, value in saved.items():
        cpu.reg_write(reg, value)
    cpu.emu_start(start, RETURN, count=2000)
    require(cpu.reg_read(UC_MIPS_REG_PC) == RETURN, "return")
    require(all(cpu.reg_read(r) == v for r, v in saved.items()), "caller state")


def coordinates(m):
    start, end, wait, timer, player, other, inp, actor, buffer = (
        (0x800777E4, 0x80077A3C, 0x800389B8, 0xD7DB0, 0xD7F88, 0xD80B4, 0x338, 0x3E0, 0xF8EE8)
        if m.ps else
        (0x8005ACA0, 0x8005AE80, 0x80028794, 0x2E83E0, 0x2C1AC0, 0x2C194C, 0x638, 0x6E0, 0xED8D0))
    cpu = m.cpu
    m.write(player, [0x80182000])
    m.write(other, [0x80183000])
    m.write(0x182000 + inp, [0x80184000])
    m.write(0x183000 + actor, [0x80185000])
    m.write(ARG0 + 0x2C, [0x3101, 0x45FE])
    waits = []

    def sample(uc, pc, size, data):
        ticks = uc.reg_read(UC_MIPS_REG_A0)
        waits.append(ticks)
        if ticks == 1:
            require(cpu.mem_read(timer, 2) == struct.pack(m.fmt + "H", 48), "timer")
            cpu.mem_write(timer, b"\0\0")
            cpu.mem_write(0x184000, struct.pack(m.fmt + "H", mask if len(waits) == 1 else 8))
        uc.reg_write(UC_MIPS_REG_PC, uc.reg_read(UC_MIPS_REG_RA))

    cpu.hook_add(UC_HOOK_CODE, sample, begin=wait, end=wait)
    for flags in (0, 16):
        for mask in range(0, 0x10000, 0x1000):
            waits.clear()
            m.write(0x18502C, [0x5030, 0x6104])
            cpu.mem_write(0x18508C, struct.pack(m.fmt + "H", flags))
            m.write(ARG1, [2])
            call(m, start, end)
            x = 0x5030 + 256 * (bool(mask & 0x2000) - bool(mask & 0x8000))
            y = 0x6104 + 256 * (bool(mask & 0x4000) - bool(mask & 0x1000))
            dx = (0x3101 - x) >> 8
            want = struct.pack(m.fmt + "hh", dx if flags else -dx, (y - 0x45FE) >> 8)
            require(waits == [1, 1, 30] and m.read(ARG1, 1) == (4,), "coordinate cursor")
            require(cpu.mem_read(buffer + 4, 4) == want, (mask, flags))


def triples(m):
    start, end, rng, finish = ((0x8007CD5C, 0x8007CF1C, 0x80032C24, 0x800564D4)
                               if m.ps else (0x8005F54C, 0x8005F6D0, 0x80015F28, 0x8003A5F0))
    cpu = m.cpu
    draws, writes = [], []

    def delta(uc, access, addr, size, value, data):
        require(size == 2, "delta width")
        writes.append(value & 0xFFFF)

    def sample(uc, pc, size, data):
        draws.append(uc.reg_read(UC_MIPS_REG_A0))
        uc.reg_write(UC_MIPS_REG_V0, 23)
        uc.reg_write(UC_MIPS_REG_PC, uc.reg_read(UC_MIPS_REG_RA))

    def check_args(uc, pc, size, data):
        require(uc.reg_read(UC_MIPS_REG_A0) == 0x80000000 + ARG0 and
                uc.reg_read(UC_MIPS_REG_A1) == 0x80000000 + ARG1, "forwarded arguments")

    cpu.hook_add(UC_HOOK_MEM_WRITE, delta, begin=ARG0 + 0x10, end=ARG0 + 0x15)
    cpu.hook_add(UC_HOOK_CODE, sample, begin=rng, end=rng)
    cpu.hook_add(UC_HOOK_CODE, check_args, begin=finish, end=finish)
    cpu.mem_write(ARG1 + 0x20, struct.pack(m.fmt + "3h", -7, 200, 60))
    for limits in [(7, 8, 0), (-9, -10, -1), (0, -32768, 32767), (4, 5, -6), (2, 3, 8)]:
        draws.clear()
        writes.clear()
        cpu.mem_write(ARG0, b"\x5A" * 0x24)
        cpu.mem_write(ARG1 + 0x18, struct.pack(m.fmt + "3h", *limits))
        call(m, start, end)
        bounds = [abs(v & ~1) * (2 if v & 1 else 1) for v in limits]
        require(draws == [n for n in bounds if n], (limits, draws))
        expected = []
        for limit, n in zip(limits, bounds):
            result = 23 % n + 1 if n else 0
            if limit & 1:
                result -= n // 2
            elif limit < 0:
                result = -result
            expected.append(result & 0xFFFF)
        require(writes == expected, (limits, writes, expected))
        require(cpu.mem_read(ARG0 + 0x10, 6) == struct.pack(m.fmt + "H", expected[-1]) + b"\x5A" * 4,
                "all three samples update delta[0]")
        require(cpu.mem_read(ARG0 + 0x18, 6) == struct.pack(m.fmt + "3h", -7, 200, 60), "finish")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    parser.add_argument("archive")
    args = parser.parse_args()
    for machine in (Machine(read_rom(args.rom)[0x1000:0xB4FC0], False), Machine(load_ps(args.archive)[0], True)):
        coordinates(machine)
        triples(machine)
        print("PS1" if machine.ps else "N64", "32 coordinate and 5 triple cases passed")
