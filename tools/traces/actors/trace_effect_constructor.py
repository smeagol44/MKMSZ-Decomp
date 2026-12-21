"""Check the effect switch, caller use and the owner-clone delay slot."""
import argparse
from collections import Counter
from struct import unpack_from

from unicorn import (UC_ERR_WRITE_PROT, UC_HOOK_CODE, UC_HOOK_MEM_WRITE_PROT,
                     UC_PROT_EXEC, UC_PROT_READ, UcError)
from unicorn.mips_const import (UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_V0,
                                UC_MIPS_REG_V1)

from clone_uses import first_use
from engine_contracts import FREE_ACTOR, FREE_CONTROLLER, POOL
from layout import layout, read_rom, require
from traces.actors.trace_effect_ownership import ACTIVE, MAKE, OWNER, create, fixture, handles
from traces.stages.trace_prison_intro import ACTOR_POOL


def callers(rom):
    counts = Counter()
    for r in layout()[0]:
        if r.role != "cpu":
            continue
        for i in range(r.start, r.end, 4):
            if unpack_from(">I", rom, i)[0] != 0x0C017BD7:
                continue
            words = unpack_from(">16I", rom, i+8)
            kind, j, _, slot = first_use(words)
            if kind == "overwritten":
                counts["overwritten"] += 1
            elif kind == "control" and slot and words[j-1] >> 26 == 3:
                counts["next call"] += 1
            else:
                require(r.name == "overlay_fire" and r.vma+i-r.start == 0x802F0C4C and
                        words[:3] == (0x12A00013, 0, 0x3C02802F) and
                        unpack_from(">I", rom, i+0x58)[0] == 0x3C02802F, "Fire branch")
                counts["both successors overwrite"] += 1
    require(counts == {"overwritten": 31, "next call": 9, "both successors overwrite": 1}, counts)


def switch(rom):
    mode = 0x8009A5F0
    special = {0: (170, 197, 1), 1: (63, 119, 0), 2: (72, 120, 2),
               3: (58, 58, 0), 4: (50, 63, 0), 5: (48, 40, 0), 14: (90, 84, 1)}
    for index in [*range(16), 0xFFFFFFFF]:
        p = fixture(rom)
        p.put(mode, 1)
        # Run through palette acquisition and stop before allocating the
        # texture. No resource selector is dereferenced in this prefix.
        p.run(MAKE, 0x8001C2B4, args=(index, 0x800B12DC, 0, 0), count=50000)
        require((p.reg(UC_MIPS_REG_A0), p.reg(UC_MIPS_REG_A1), p.get(mode)) ==
                special.get(index, (64, 64, 0)), ("dimensions", index))
        # Resume with an injected negative texture result and verify restore.
        p.reg(UC_MIPS_REG_V0, 0xFFFFFFFF)
        p.run(0x8005F084, count=50000,
              end=0x8005F338)
        require(p.get(mode) == 1, "saved mode")


def latch(rom, capacity, protected):
    p = fixture(rom)
    if not capacity:
        p.put(FREE_CONTROLLER, 0)
    if protected:
        p.cpu.mem_protect(0, 4096, UC_PROT_READ | UC_PROT_EXEC)
    original = p.get(0x708)
    child = p.get(FREE_CONTROLLER)
    actor = ACTOR_POOL if child else 0
    visited, faults = [], []

    def capture(cpu, pc, size, data):
        visited.append(pc)
        if pc == 0x8005F2EC:
            require(p.get(pc-4) == 0x08017CCE and p.get(pc) == 0xAC620708,
                    "jump to epilogue with word store in slot")
            require(p.reg(UC_MIPS_REG_V0) == 1 and p.reg(UC_MIPS_REG_V1) == child and
                    p.get(OWNER) == child and p.get(ACTOR_POOL + 4) == child, "owner publication")
            require(p.get(ACTIVE) == actor and p.get(POOL+0x6E0) == actor and
                    p.get(FREE_ACTOR) == ACTOR_POOL + (0x118 if child else 0),
                    "removal and current actor before store")

    def fault(cpu, access, address, size, value, data):
        faults.append((address, size, value))
        return False

    p.cpu.hook_add(UC_HOOK_CODE, capture, begin=0x8005F2E8, end=0x8005F2EC)
    p.cpu.hook_add(UC_HOOK_MEM_WRITE_PROT, fault)
    try:
        result = create(p)
    except UcError as ex:
        require(protected and not child and ex.errno == UC_ERR_WRITE_PROT and
                faults == [(0x708, 4, 1)] and p.get(0x708) == original, ("delay fault", ex, faults))
    else:
        require((child or not protected) and result == actor and not faults and
                p.get(child+0x708) == 1, "completed latch")
        if child:
            require(p.get(0x708) == original and p.get(child+0x6E0) == actor, "owner backing")
    require(visited == [0x8005F2E8, 0x8005F2EC], "attempted slot")
    handles(p, True)  # Clone failure also leaves both handles busy.


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    callers(rom)
    switch(rom)
    for available in (True, False):
        for protected in (True, False):
            latch(rom, available, protected)
    print("41 direct callers, 17 switch inputs and four owner-latch cases passed.")


if __name__ == "__main__":
    main()
