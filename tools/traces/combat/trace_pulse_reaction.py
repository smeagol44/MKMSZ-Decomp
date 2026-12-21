"""Follow the stock pulse reaction through a round trip via controller context."""
import argparse

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.mips_const import UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_A2

from engine_contracts import CURRENT, OBJECT, PARENT, Probe, phys
from layout import read_rom, require

SOURCE, OTHER = 0x80310000, 0x80311000
SCHED = 0x802E71F8
MASK = 0xFFFFFFFF


def exercise(rom, flip, airborne, approach, interrupt):
    p = Probe(rom)
    offset = 0x3C00 if flip else -0x3C00
    initial = offset + (0x4000 if approach else -0x4000) * (1 if flip else -1)
    p.put(CURRENT, PARENT)
    p.put(0x802C1AC0, PARENT)
    p.put(PARENT + 0x6E0, OBJECT)
    p.put(PARENT + 0x680, SOURCE)
    p.put(PARENT + 0x6B2, airborne, 2)
    p.put(SOURCE + 0x6E0, OTHER)
    p.put(OBJECT + 0x2C, initial & MASK)
    p.put(OBJECT + 0x8C, 16*flip, 2)
    p.put(PARENT + 0x60, 0xDEADBEEF)
    waits, rates, clears = [], [], []
    last, queries = [], []

    def at_code(cpu, pc, *_):
        if pc == 0x80031CA8:
            rates.append(cpu.reg_read(UC_MIPS_REG_A2))
            require(p.get(OBJECT+0x18) == airborne * 0x20000, "vertical motion")
        elif pc == 0x8007CB28:
            # Wait has saved its real register image in the controller.
            # Shorten the scheduler interval to one immediate redispatch.
            require(cpu.reg_read(UC_MIPS_REG_A0) == SCHED and
                    cpu.reg_read(UC_MIPS_REG_A1) == PARENT + 8, "context save")
            require(p.get(PARENT+0x6DA, 2) == 1, "wait")
            waits.append(p.get(OBJECT + 0x2C))
            if approach and len(waits) == 1:
                p.put(OBJECT + 0x2C, (offset - 0x400) & MASK)
            if interrupt == 1:
                p.put(SOURCE + 0x6AA, 0x610, 2)
            elif interrupt == 2:
                p.put(SOURCE + 0x6BE, 4, 2)
            # Restore from the context just saved. No a0 stub at return.
            cpu.reg_write(UC_MIPS_REG_A0, PARENT + 8)
        elif pc == 0x8002B690:
            queries.append(cpu.reg_read(UC_MIPS_REG_A0))
        elif pc == 0x800328FC:
            last.append(cpu.reg_read(UC_MIPS_REG_A0))

    def writes(cpu, access, address, size, value, *_):
        if last:
            clears.append((phys(address)-phys(PARENT), size, value))

    p.cpu.hook_add(UC_HOOK_CODE, at_code)
    p.cpu.hook_add(UC_HOOK_MEM_WRITE, writes, begin=phys(PARENT), end=phys(PARENT)+0x71F)
    p.run(0x80045EFC, 0x80032D28, count=30000,
          stubs={0x80053028: 0, 0x8002FE54: 0, 0x8003044C: 0, 0x800304C0: 0,
                 0x80031CA8: 0, 0x80031EF0: 0, 0x80053D28: 0, 0x800008D4: 0, 0x800008DC: 0})
    require(rates == [0x20000]*approach, "velocity argument")
    require(len(waits) == approach + (1 if interrupt else 20), "wait count")
    expected = offset + ((-0x400 if approach else 0x400) if interrupt else 0)
    require(p.get(OBJECT + 0x2C) == expected & MASK, "horizontal oscillation")
    require(queries == [OBJECT] * (1 + approach) + [PARENT + 8],
            "motion query accepts actor and forwarded context addresses")
    require(last == [PARENT + 8], "handoff must use the resumed context as a0")
    require(clears == [(n, 4, 0) for n in (0x20, 0x1C, 0x18, 0x60, 0x1C)], clears)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    for case in range(24):
        exercise(rom, case & 1, case >> 1 & 1, case >> 2 & 1, case >> 3)
    print("24 pulse cases, final context argument and five clear stores per case")
