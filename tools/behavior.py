"""Bounded MIPS execution tests. No BIOS, OS, devices, audio or full-game boot."""
import argparse
import struct

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_BIG_ENDIAN, UC_MODE_MIPS32, UC_MODE_LITTLE_ENDIAN
from unicorn.mips_const import UC_MIPS_REG_A0, UC_MIPS_REG_PC, UC_MIPS_REG_RA, UC_MIPS_REG_V0

from layout import read_rom, require
from ports import load_ps

EMPTY = 0xFFFFFFFF
RETURN = 0x801E0000
RESULT = 0x001D0000
CANARY = 0xDEADBEEF


class Machine:
    def __init__(self, code, ps):
        self.fmt = "<" if ps else ">"
        self.cpu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 |
                      (UC_MODE_LITTLE_ENDIAN if ps else UC_MODE_BIG_ENDIAN))
        self.cpu.mem_map(0, 0x400000)
        self.ps = ps
        self.cpu.mem_write(0x10000 if ps else 0x400, code)
        self.live = 0xACE28 if ps else 0xA600C
        self.entries = ((0x8004B004, 0x8004BF6C, 0x8004C0B0, 0x80051DC8, 0x80051E18)
                        if ps else
                        (0x800741B4, 0x80075320, 0x80075448, 0x8007AD00, 0x8007AD4C))

    def write(self, addr, values):
        self.cpu.mem_write(addr, struct.pack(self.fmt+str(len(values))+"I", *values))

    def read(self, addr, size):
        return struct.unpack(self.fmt+str(size)+"I", self.cpu.mem_read(addr, size*4))

    def run(self, index, slots, arg=0):
        self.write(self.live, slots)
        self.write(RESULT, (CANARY,))
        self.cpu.reg_write(UC_MIPS_REG_RA, RETURN)
        self.cpu.reg_write(UC_MIPS_REG_A0, arg)
        self.cpu.reg_write(UC_MIPS_REG_V0, CANARY)
        self.cpu.emu_start(self.entries[index], RETURN, count=300)
        require(self.cpu.reg_read(UC_MIPS_REG_PC) == RETURN, "instruction limit")
        return (self.cpu.reg_read(UC_MIPS_REG_V0), self.read(self.live, 10),
                self.read(RESULT, 1)[0])


    def animation(self, period):
        ctrl = 0x180000
        pointer, offset, start = ((0xD8118, 0x3A6, 0x80043958) if self.ps else
                                  (0x2ECE20, 0x6A6, 0x80031724))
        self.write(pointer, (0x80000000 | ctrl,))
        self.cpu.mem_write(ctrl + offset - 2, b"\xA5" * 8)
        self.cpu.reg_write(UC_MIPS_REG_RA, RETURN)
        self.cpu.reg_write(UC_MIPS_REG_A0, period)
        self.cpu.emu_start(start, RETURN, count=24)
        require(self.cpu.reg_read(UC_MIPS_REG_PC) == RETURN, "animation did not return")
        return struct.unpack(self.fmt+"4H", self.cpu.mem_read(ctrl + offset - 2, 8))


def check(rom, exe):
    ports = [Machine(rom[0x1000:0xB4FC0], False), Machine(exe, True)]
    total = 0
    for mask in range(1024):
        slots = tuple(i if mask & (1 << i) else EMPTY for i in range(10))
        first = next((i for i, item in enumerate(slots) if item != EMPTY), CANARY)
        changed = list(slots)
        if EMPTY in slots:
            changed[slots.index(EMPTY)] = 7
        for m in ports:
            require(m.run(0, slots)[:2] == (mask.bit_count(), slots), ("count", mask))
            require(m.run(1, slots, RESULT | 0x80000000)[1:] == (slots, first), ("find", mask))
            require(m.run(2, slots, 7)[:2] == (int(EMPTY in slots), tuple(changed)), ("insert", mask))
        total += 3
    for value in [*range(256), 0x7FFFFFFF, 0x80000000, EMPTY]:
        slots = (value,)*10
        want = (EMPTY,)*10 if value == 11 or 13 <= value <= 46 else slots
        for m in ports:
            require(m.run(3, slots)[1] == want, ("sanitize", value))
        total += 1
    for m in ports:
        template = tuple(range(10, 20))
        m.write(m.live-40, template)
        require(m.run(4, (EMPTY,)*10)[1] == template, "template copy")
    print(total+1, "paired inventory cases passed")
    for period in range(65536):
        expected = (0xA5A5, period, period if period == 0xFFF else 1, 0xA5A5)
        for m in ports:
            require(m.animation(period) == expected, ("animation", period))
    print("65536 paired animation period cases passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("rom")
    parser.add_argument("archive")
    args = parser.parse_args()
    check(read_rom(args.rom), load_ps(args.archive)[0])
