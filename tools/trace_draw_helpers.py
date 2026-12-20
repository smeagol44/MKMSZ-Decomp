"""Compare the standalone texture and mode helpers with the inlined quad path."""
import argparse
from itertools import product
import struct

from behavior import Machine, RETURN
from layout import read_rom, require
from unicorn.mips_const import (UC_MIPS_REG_A0, UC_MIPS_REG_PC, UC_MIPS_REG_RA,
                                UC_MIPS_REG_SP, UC_MIPS_REG_V0)
from workpkg import tail_references

FRAME, NODE, TILE, BUFFER = 0x1C0000, 0x180000, 0x181000, 0x184000
K0 = 0x80000000
CACHE = (0x2C1AB4, 0x2C1BD4, 0xC11C4, 0x10BCA4, 0x2ECD8C, 0xC1F70, 0x10BD18, 0x2E82A4)


def invoke(m, pc, *args):
    cpu = m.cpu
    cpu.reg_write(UC_MIPS_REG_SP, K0 + FRAME)
    cpu.reg_write(UC_MIPS_REG_RA, RETURN)
    for i, arg in enumerate(args[:4]):
        cpu.reg_write(UC_MIPS_REG_A0 + i, arg)
    if len(args) > 4:
        m.write(FRAME + 16, args[4:])
    cpu.emu_start(pc, RETURN, count=2000)
    require(cpu.reg_read(UC_MIPS_REG_PC) == RETURN, "no return")
    return cpu.reg_read(UC_MIPS_REG_V0)


def observe(m, state, mode, combine, combined):
    m.write(0x2C18F0, [K0 + BUFFER])
    m.cpu.mem_write(BUFFER, bytes([0xA5 if combined else 0xCF]) * 256)
    for address, value in zip(CACHE, state):
        m.write(address, [value])
    if combined:
        invoke(m, 0x8001ED00, K0 + NODE)
    else:
        loaded = invoke(m, 0x80017180, 7, 2, 4, 9, 19, 3)
        require(loaded == int(state[0] != 7 or state[5] != 3), "load indicator")
        synced = invoke(m, 0x800175D0, mode, combine, loaded)
        require(synced == int(loaded or state[6:] != (mode, combine)), "synchronization indicator")
    size = m.read(0x2C18F0, 1)[0] - K0 - BUFFER
    require(0 <= size <= 256 and size % 8 == 0, "list cursor")
    if combined:
        require(m.read(BUFFER + size - 16, 4) == (0x0400103F, NODE + 8, 0xB1020006, 0x20604),
                "quad suffix")
        size -= 16
    return bytes(m.cpu.mem_read(BUFFER, size)), tuple(m.read(addr, 1)[0] for addr in CACHE)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    for a, b in ((0x80017180, 0x800175D0), (0x800175D0, 0x8001780C)):
        off = a - 0x7FFFF400
        require(not tail_references(rom, "global", a, b, set(range(off, off + b - a, 4))),
                "review external references")
    m = Machine(rom[0x1000:0xB4FC0], False)
    m.write(NODE + 4, [K0 + TILE])
    # The signed tile selector 0x800 addresses tiles + 4.
    m.cpu.mem_write(TILE + 4, struct.pack(">hhBBBB", 0, 7, 2, 4, 9, 19))
    m.write(0xED940 + 4 * 7, [K0 + 0x120000])
    m.write(0x290A00 + 8 * 3, [1 << 16])
    m.write(0x2E73E0 + 4, [K0 + 0x150000])
    count = 0
    for flags, mode, combine, filt, hit in product((0, 0x80), (0x404240, 0x484340, 0xC087008, 0xC084000),
                                                    range(3), (0, 1), range(16)):
        m.cpu.mem_write(NODE + 0x48, struct.pack(">4HI", 0, 0x800, 3, combine, mode))
        m.write(0x9F6C8, [filt])
        m.cpu.mem_write(0x2E83F0 + 16 * 7, struct.pack(">6h", flags, 0, 32, 32, 32, 32))
        initial = (7 if hit & 1 else 8, 2, 4, 9, 19, 3 if hit & 2 else 2,
                   mode if hit & 4 else 1, combine if hit & 8 else 3)
        require(observe(m, initial, mode, combine, False) == observe(m, initial, mode, combine, True), "commands or cache")
        count += 1
    print(count, "standalone and inlined draw cases agree")
