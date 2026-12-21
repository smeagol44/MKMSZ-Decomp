"""Exercise the held burst through the original player launcher with a synthetic list."""
import argparse
import struct

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import (UC_MIPS_REG_A1, UC_MIPS_REG_RA, UC_MIPS_REG_SP,
                                UC_MIPS_REG_V0, UC_MIPS_REG_V1)

from engine_contracts import (CONTROLLER_COUNT, CURRENT, DESCRIPTOR, FREE_ACTOR, FREE_CONTROLLER,
                              OBJECT, PARENT, RETURN, SENTINEL, STACK, Probe, phys)
from layout import layout, read_rom, require
from traces.inventory.trace_inventory_isolation import SAVED_NEXT, chain
from traces.stages.trace_prison_intro import payload
from traces.stages.trace_water_successor import BANK, CLONE, DROPLET, ISOLATE, PALETTE, TEXTURE, WAIT

BURST = 0x800604CC


def launchers(rom):
    """Follow adjacent lui/addiu pairs through the first clone, including its slot."""
    found = []
    for scope in layout()[0]:
        if scope.role != "cpu":
            continue
        for off in range(scope.start, scope.end - 4, 4):
            setup = struct.unpack_from(">II", rom, off)
            if setup not in ((0x3C058006, 0x24A504CC), (0x3C108006, 0x261004CC)):
                continue
            pc = scope.vma + off - scope.start
            p = Probe(rom, scope.name)
            p.put(CURRENT, PARENT)
            p.reg(UC_MIPS_REG_V1, PARENT)
            # Synthetic scratch destinations for preceding endpoint stores.
            p.run(pc, CLONE, args=(0x15, 0, PARENT, PARENT), count=40)
            require(p.reg(UC_MIPS_REG_A1) == BURST, (scope.name, hex(pc)))
            found.append((scope.name, p.reg(UC_MIPS_REG_RA) - 8))
            if pc == 0x80056718:
                # s0 is preserved through clone and the modeled wait.
                p.run(pc, 0x8005674C, stubs={CLONE: 0, WAIT: 0})
                p.run(0x8005674C, CLONE)
                require(p.reg(UC_MIPS_REG_A1) == BURST, "uppercut second request")
                found.append((scope.name, p.reg(UC_MIPS_REG_RA) - 8))
    require(len(found) == len(set(found)) == 20, "burst launches")
    return found


def fixture(rom, bank, live, parked, successor):
    """Build an intact player suffix or an isolated list using real pool operations."""
    p = Probe(rom)
    p.run(0x80028280, 0x800282F4)
    p.reg(UC_MIPS_REG_SP, STACK)

    def clone(kind):
        return p.run(CLONE, args=(kind, RETURN))[0]

    for _ in range(parked):
        clone(0x15)
    player = clone(1)
    p.put(CURRENT, player)
    p.run(ISOLATE)
    old = clone(0x15) if successor else 0
    if old:
        p.put(old + 0x6F4, 0xABCD)
    p.put(CURRENT, SENTINEL)
    for _ in range(live - 2 - parked - int(successor)):
        clone(0x15)
    p.put(CURRENT, player)
    p.put(player + 0x6E0, OBJECT)
    p.put(0x802C1AC0, player)
    p.put(0x802E73DC, OBJECT)
    p.put(OBJECT + 0x7C, DESCRIPTOR)
    p.put(DESCRIPTOR + 4, 32, 2)
    p.put(DESCRIPTOR + 6, 96, 2)
    p.put(OBJECT + 0x78, 4, 2)
    # Use actual bounds helpers, parameter writes and class-15 clone.
    p.run(0x8004F0B4, 0x8004F16C)
    burst = p.get(player)
    require(p.get(burst + 8) == BURST and p.get(burst + 0x708) == 8, "player launch")
    require(p.get(burst) == old and p.get(CONTROLLER_COUNT, 2) == live, "burst adjacency")
    active = chain(p, SENTINEL)
    saved = chain(p, SAVED_NEXT)
    free = chain(p, FREE_CONTROLLER)
    require(len(active) == live - parked and len(saved) == parked and len(free) == 65 - live
            and len(set(active + saved + free)) == 65, "list partition")
    p.put(CURRENT, burst)
    p.put(FREE_ACTOR, OBJECT + 0x400)
    p.put(0x80291C10, BANK)
    p.cpu.mem_write(phys(BANK), bank)
    return p, burst, old


def exercise(rom, bank, live, parked, successor):
    p, burst, old = fixture(rom, bank, live, parked, successor)
    callbacks = []
    p.cpu.hook_add(UC_HOOK_CODE, lambda *args: callbacks.append(1), begin=0x80030700, end=0x80030700)
    stubs = {PALETTE: 0x90, TEXTURE: 10}
    if live == 65 and not old:
        p.run(BURST, 0x800607A0, stubs=stubs)
        require(not callbacks and p.reg(UC_MIPS_REG_V1) == 0 and p.reg(UC_MIPS_REG_V0) == burst,
                "zero-base store operands")
        return
    p.run(BURST, WAIT, stubs=stubs)
    require(not callbacks and p.get(burst + 0x6E0) == OBJECT + 0x400, "initial actor and stream")
    attempts = min(8, max(1, 57 - live))
    require(p.get(burst + 0x680) == attempts, ("outstanding", live))
    if live == 65:
        require(p.get(burst) == old and p.get(old + 0x6F4) == burst, "prior successor overwritten")
        return
    node = p.get(burst)
    for _ in range(attempts):
        require(p.get(node + 8) == DROPLET and p.get(node + 0x6F4) == burst, "child link")
        node = p.get(node)
    require(node == old, "all attempts linked")
    if live == 64:
        # The sole child obtains a controller but cannot obtain a copy actor.
        # Its real exit unlinks and recycles the controller without accounting.
        child = p.get(burst)
        p.put(CURRENT, child)
        p.reg(UC_MIPS_REG_SP, STACK - 0x1000)
        p.put(FREE_ACTOR, 0)
        p.run(DROPLET, 0x8007CA9C)
        require(p.get(FREE_CONTROLLER) == child and p.get(burst) == old
                and p.get(burst + 0x680) == 1, "missed child completion")


def main():
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument("rom")
    rom = read_rom(args.parse_args().rom)
    for scope, pc in launchers(rom):
        print(f"{scope}/{pc:08X}")
    bank = payload(rom, "87")
    for parked in (0, 32):
        for live in (49, 50, 56, 57, 64, 65):
            for successor in (False, True):
                exercise(rom, bank, live, parked, successor)
    print("Verified 20 burst launch paths and 24 synthetic pool cases")


if __name__ == "__main__":
    main()
