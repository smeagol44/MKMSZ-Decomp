"""Check the award inputs and popup allocation from Earth monk setup.

All four defeat-process allocations succeed in the popup fixtures. Only the
experience popup varies. See trace_earth_successor for the setup limits.
"""
import argparse

from unicorn import (UC_ERR_WRITE_PROT, UC_HOOK_CODE, UC_HOOK_MEM_WRITE,
                     UC_PROT_EXEC, UC_PROT_READ, UcError)
from unicorn.mips_const import UC_MIPS_REG_PC, UC_MIPS_REG_V0

from engine_contracts import (ARGS, FREE_ACTOR, FREE_CONTROLLER, POOL, STRIDE, phys)
from layout import read_rom, require
from traces.stages.trace_earth_successor import (DELAYED, ENTRY, EXPERIENCE, RESOURCE, SOUND_AND_WAIT,
                                   TOTAL, setup)

SITE, STORE = 0x8002E1D4, 0x8002E1DC


def reward_width(rom):
    # Pass raw register words directly to distinguish masking from caller
    # conversion. Type 0x19 has a 0x100 multiplier in the stock table.
    for amount, total, tally in ((0x10000, 1, 0xFFFD), (0x10005, 5, 2), (0x18001, 1425, 0x7FFE)):
        p, parent, actor = setup(rom, 0, 0, 1)
        require(p.get(actor + 0x78, 2) == 25 and p.get(0x8009F7C0 + 4*25) == 256, "weight")
        p.put(TOTAL, 0)
        p.put(parent + 0x6C6, 0xFFFD, 2)
        p.run(EXPERIENCE, args=(parent, amount))
        require(p.get(TOTAL) == total and p.get(parent + 0x6C6, 2) == tally, "award widths")


def popup(rom, tier, success, protected):
    p, parent, actor = setup(rom, tier-1, 0, 5 if success else 4)
    xp = 80 if tier == 1 else 240
    p.put(TOTAL, xp)
    if protected:
        p.cpu.mem_protect(0, 0x1000, UC_PROT_EXEC | UC_PROT_READ)
    order, writes = [], []

    def observe(cpu, pc, *_):
        if pc == EXPERIENCE:
            require(p.reg(ARGS[0]) == parent and p.reg(ARGS[1]) == 25, "XP parameters")
            require(p.get(FREE_ACTOR) == actor and p.get(actor + 0x78, 2) == 25, "XP actor")
            node = p.get(parent)
            require(node and p.get(node + 8) == DELAYED and p.get(node + 0x6DA, 2) == 12,
                    "monk's fourth allocation")
        elif pc == SITE:
            require(p.get(TOTAL) == xp+25 and p.get(parent + 0x6C6, 2) == 25, "XP before clone")
            order.append((pc, p.get(FREE_CONTROLLER)))
        elif pc == STORE:
            order.append((pc, p.reg(UC_MIPS_REG_V0)))

    def write(cpu, access, addr, size, value, _):
        pc = p.reg(UC_MIPS_REG_PC)
        if pc == STORE or phys(addr) < 0x1000:
            writes.append((pc, phys(addr), size, value))

    p.cpu.hook_add(UC_HOOK_CODE, observe)
    p.cpu.hook_add(UC_HOOK_MEM_WRITE, write, begin=phys(POOL), end=phys(POOL)+65*STRIDE-1)
    p.cpu.hook_add(UC_HOOK_MEM_WRITE, write, begin=0, end=0xFFF)
    require(p.get(SITE) == 0x0C00A0C3, "clone JAL")
    try:
        p.run(ENTRY, 0x80028564, (RESOURCE + 20*(tier-1), 0, 0x140, 0x141),
              stubs=SOUND_AND_WAIT, count=300000)
    except UcError as exc:
        if not protected or exc.errno != UC_ERR_WRITE_PROT:
            raise
    else:
        require(not protected, "expected synthetic write protection")
    base = POOL + 64*STRIDE if success else 0
    require(order == [(SITE, base), (STORE, base)], order)
    require(writes == [(STORE, phys(base)+0x680, 4, tier)], writes)
    if success:
        require(p.get(parent) == base and p.get(base + 8) == 0x80062FF0, "popup")
    if protected:
        require(p.get(0x802F5D48) == 0x7FF0FFFF, "interrupted before emitter stop")
    else:
        require(p.get(base + 0x680) == tier and not p.get(0x802F5D48), "tier and cleanup")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    reward_width(rom)
    for tier in (1, 2):
        for success, protected in ((True, False), (False, False), (False, True)):
            popup(rom, tier, success, protected)
    print("Resident 8002E104: three input words and six popup pressure cases passed")
