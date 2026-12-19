"""Check stock actor list publication against stable signed ordering."""
import argparse
from itertools import permutations
import struct

from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_MEM_WRITE
from unicorn.mips_const import (
    UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_PC, UC_MIPS_REG_RA, UC_MIPS_REG_SP,
)

from behavior import Machine, RETURN
from layout import read_rom, require


HEAD, STACK = 0x111C98, 0x1C0000
KSEG0 = 0x80000000
KEYS = (
    (-32768, 2**31 - 1), (-1, 0), (0, 2**31 - 1),
    (0, -(2**31)), (0, 2**31 - 1), (32767, -(2**31)),
)


def check(rom):
    machine = Machine(rom[0x1000:0xB4FC0], False)
    cpu = machine.cpu
    actors = [0x180000 + i * 0x118 for i in range(len(KEYS))]
    # Unicorn can report the same store twice at a branch-likely destination.
    # Check the complete footprint and final links, not event multiplicity.
    writes = set()

    def observe(uc, kind, address, size, value, data):
        require(not STACK - 32 <= address < STACK, "unexpected stack access")
        if kind == UC_MEM_WRITE:
            writes.add((address, size, value))

    cpu.hook_add(UC_HOOK_MEM_READ | UC_HOOK_MEM_WRITE, observe)
    calls = 0
    for order in permutations(range(len(actors))):
        machine.write(HEAD, [0])
        for pos, index in enumerate(order):
            actor = actors[index]
            layer, y = KEYS[index]
            machine.write(actor, [0xDEADBEEF])
            cpu.mem_write(actor + 0x5C, struct.pack(">h", layer))
            cpu.mem_write(actor + 0x30, struct.pack(">i", y))
            cpu.reg_write(UC_MIPS_REG_SP, KSEG0 + STACK)
            cpu.reg_write(UC_MIPS_REG_RA, RETURN)
            cpu.reg_write(UC_MIPS_REG_A0, KSEG0 + actor)
            cpu.reg_write(UC_MIPS_REG_A1, KSEG0 + HEAD)
            writes.clear()
            cpu.emu_start(0x80024650, RETURN, count=256)
            require(cpu.reg_read(UC_MIPS_REG_PC) == RETURN and
                    cpu.reg_read(UC_MIPS_REG_SP) == KSEG0 + STACK, "return or frame")
            expected = sorted(order[:pos + 1], key=KEYS.__getitem__, reverse=True)
            slot = expected.index(index)
            previous = actors[expected[slot - 1]] if slot else HEAD
            successor = KSEG0 + actors[expected[slot + 1]] if slot < pos else 0
            require(writes == {(actor, 4, successor), (previous, 4, KSEG0 + actor)},
                    (order, pos, writes))
            link = HEAD
            for i in expected:
                require(machine.read(link, 1) == (KSEG0 + actors[i],), (order, pos, i))
                link = actors[i]
            require(machine.read(link, 1) == (0,), "unterminated list")
            calls += 1
    print(calls, "stock actor insertions passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("rom")
    check(read_rom(parser.parse_args().rom))
