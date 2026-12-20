"""Paired resident checks. Use stock code, synthetic controllers and no stage loader."""
import argparse
from itertools import product

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import (UC_MIPS_REG_A0, UC_MIPS_REG_PC, UC_MIPS_REG_RA,
                                UC_MIPS_REG_S4, UC_MIPS_REG_SP, UC_MIPS_REG_V1)

from layout import read_rom, require
from ports import load_ps
from trace_resident_pairs import ACTOR, CTRL, DATA, K0, MASK, OTHER, call, machine


def scaling(m):
    bounds = (0x8007A818, 0x8007A880) if m.ps else (0x8005D9EC, 0x8005DA5C)
    factors = (-2**31, -0x1234567, -129, -1, 0, 1, 127, 128, 129, 65535, 2**31 - 1)
    for start, factor in product(range(256), factors):
        expected = bytearray((i + start) & 255 for i in range(48))
        m.cpu.mem_write(DATA, bytes(expected))
        for offset in (4, 5, 6):
            word = (expected[offset] * factor) & MASK
            signed = word - 2**32 if word >= 2**31 else word
            expected[offset] = int(signed / 128) & 255
        call(m, *bounds, K0 + DATA, factor)
        require(m.cpu.mem_read(DATA, len(expected)) == expected, "single triple")


def airborne(m):
    """Stop at the partner install, before the platform-specific sound paths."""
    if m.ps:
        start, partner, install, offset = 0x8005F288, 0x8005F480, 0x80045454, 0x300
        callees = (0x80038604, 0x80044C10, 0x80041D78, 0x80043958,
                   0x800389B8, 0x80043980, 0x80044610, 0x80041E48)
    else:
        start, partner, install, offset = 0x80054880, 0x80054A08, 0x80032CD4, 0x600
        callees = (0x80028488, 0x80032734, 0x8002FE54, 0x80031724,
                   0x80028794, 0x8003174C, 0x800321D0, 0x8002FF18)
    counts = dict(zip(callees, (2, 3, 2, 1, 1, 0, 4, 0), strict=True))
    cpu = m.cpu
    events = []

    def intercept(cpu, pc, size, data):
        if pc not in counts:
            return
        args = tuple(cpu.reg_read(UC_MIPS_REG_A0 + i) for i in range(counts[pc]))
        if pc == callees[6]:
            args += m.read(cpu.reg_read(UC_MIPS_REG_SP) - K0 + 16, 2)
        if pc == callees[5]:
            require(m.read(ACTOR + 0x18, 1) == (0xFFEF147B,), "initial phase")
            m.write(ACTOR + 0x18, [0])
        events.append(args)
        cpu.reg_write(UC_MIPS_REG_PC, cpu.reg_read(UC_MIPS_REG_RA))

    hook = cpu.hook_add(UC_HOOK_CODE, intercept)
    for target in (CTRL, DATA):
        events.clear()
        cpu.reg_write(UC_MIPS_REG_SP, 0x801C0000)
        cpu.reg_write(UC_MIPS_REG_S4, K0 + target)
        for i, arg in enumerate((11, 22, 33, 44)):
            cpu.reg_write(UC_MIPS_REG_A0 + i, arg)
        m.write(CTRL + offset + 0x40, [K0 + OTHER])
        m.write(ACTOR + 0x30, [0xFFDD1234])
        cpu.emu_start(start, install, count=200)
        require(cpu.reg_read(UC_MIPS_REG_PC) == install, "partner install")
        require(events == [(0, 0x8000), (K0 + CTRL, K0 + ACTOR, 0x1CCCC), (0, 30), (15,),
                           (1,), (), (K0 + ACTOR, 13, 13, 0x8000, 5, MASK), ()], "motion calls")
        require(m.read(target + offset + 0x90, 4) == (11, 44, 33, 22), "s4 destination")
        require(m.read(CTRL + offset + 0xB4, 1) == (0xFFFFFFDD,), "floor")
        require(cpu.reg_read(UC_MIPS_REG_A0) == K0 + OTHER and
                cpu.reg_read(UC_MIPS_REG_A0 + 1) == partner, "install arguments")
    cpu.hook_del(hook)

    for word in (0x7FFF, 0x8000, 0xFFFF, 159, 160, 0x123400A0):
        m.write(ACTOR + 0x2C, [0xCAFE, 0xBABE])
        cpu.reg_write(UC_MIPS_REG_SP, 0x801C0000)
        cpu.reg_write(UC_MIPS_REG_V1, word)
        cpu.emu_start(partner, callees[2], count=30)
        require(cpu.reg_read(UC_MIPS_REG_PC) == callees[2], "partner stream selection")
        side = (word & 0x7FFF) - (word & 0x8000)
        x = 0x106 if side < 160 else 0x39
        require(m.read(ACTOR + 0x2C, 2) == ((x << 16) | 0xCAFE, 0x00EFBABE), "v1 placement")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    parser.add_argument("ps_zip")
    args = parser.parse_args()
    rom = read_rom(args.rom)
    exe, _ = load_ps(args.ps_zip)
    for ps in (False, True):
        m = machine(rom, exe, ps)
        scaling(m)
        airborne(m)
    print("N64 and PS1 each passed 2,816 scale cases, two s4 destinations and six v1 inputs")


if __name__ == "__main__":
    main()
