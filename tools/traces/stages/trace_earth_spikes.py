"""Run one stock Earth wall-spike cycle in the partial Earth scene.

Real linked mesh and region lists, fabricated player contact and controller
pressure. Sound and waits return immediately. No other process is run.
"""
import argparse

from unicorn import (UC_ERR_WRITE_PROT, UC_HOOK_CODE, UC_HOOK_MEM_WRITE,
                     UC_PROT_EXEC, UC_PROT_READ, UcError)
from unicorn.mips_const import UC_MIPS_REG_A0, UC_MIPS_REG_PC, UC_MIPS_REG_V0

from engine_contracts import CONTROLLER_COUNT, CURRENT, FREE_CONTROLLER, phys
from layout import read_rom, require
from traces.stages.trace_earth_rope import CONTROL, PLAYER, scene

WAIT, CLONE = 0x80028794, 0x8002830C
ENTRY, SITE, STORE = 0x802F071C, 0x802F0A40, 0x802F0A58


def cycle(rom, variant, outcome, success, protected):
    enabled = outcome != "disabled"
    hit = outcome in ("hit", "lethal")
    lethal = outcome == "lethal"
    p = scene(rom, 6, 3 if enabled else 2, False)
    ids = 0x802F5C58 if variant else 0x802F5C2C
    length = 11 if variant else 20
    require(all(p.get(ids + 2*i, 2) for i in range(length)) and
            not p.get(ids + 2*length, 2), "region list")
    region = p.get(ids, 2)
    record = p.get(0x80111FF8) + 72*region
    vertex = p.get(p.get(0x800BF28C) + 4*region) + 6*p.get(p.get(record + 4), 2)
    require(p.get(vertex, 2) == 192, "initial vertex")

    controller = p.run(CLONE, args=(0x53, ENTRY))[0]
    require(controller != 0, "spike process")
    while p.get(FREE_CONTROLLER) and (not success or p.get(p.get(FREE_CONTROLLER))):
        p.run(CLONE, args=(0x15, WAIT))
    base = p.get(FREE_CONTROLLER)
    require(bool(base) == success, "free list")
    p.put(CURRENT, controller)
    p.put(controller + 0x714, ids)
    p.put(controller + 0x718, variant*60)
    player = PLAYER + 0x200*variant
    p.fill(player, 0x118, 0)
    p.put(0x802E73DC, player)
    p.put(CONTROL + 0x6E0, player)
    p.put(player + 0x7C, player + 0x108)
    x = (p.get(record + 44) + (1 if not variant else -1)) << 8
    y = p.get(record + 48)
    p.put(player + 0x2C, x)
    p.put(player + 0x30, (y + 22) << 8)
    p.put(player + 0x8C, variant*0x10, 2)
    p.put(CONTROL + 0x6B0, int(hit), 2)
    p.put(CONTROL + 0x654, 16 if lethal else 100, 2)
    require(p.get(SITE) == 0x0C00A0C3, "clone JAL")
    if protected:
        p.cpu.mem_protect(0, 0x1000, UC_PROT_EXEC | UC_PROT_READ)
    waits, writes, order = [], [], []

    def observe(cpu, pc, *_):
        if pc == WAIT:
            waits.append((p.reg(UC_MIPS_REG_A0), p.get(vertex, 2)))
        elif pc == SITE:
            order.append((pc, p.get(FREE_CONTROLLER)))
        elif pc == STORE:
            order.append((pc, p.reg(UC_MIPS_REG_V0)))

    def write(cpu, access, addr, size, value, _):
        pc = p.reg(UC_MIPS_REG_PC)
        if SITE + 8 <= pc <= STORE or phys(addr) < 0x1000:
            writes.append((pc, phys(addr), size, value & 0xFFFFFFFF))

    p.cpu.hook_add(UC_HOOK_CODE, observe)
    p.cpu.hook_add(UC_HOOK_MEM_WRITE, write, begin=phys(base), end=phys(base) + 0xFFF)
    try:
        p.run(ENTRY, 0x80028564 if lethal or not enabled else 0x802F0B40,
              stubs={WAIT: 0, 0x80064FA4: 0x3F, 0x80064C18: 0}, count=500000)
    except UcError as exc:
        if not protected or exc.errno != UC_ERR_WRITE_PROT:
            raise
    else:
        require(not protected, "expected synthetic write protection")
    expected = []
    if enabled:
        if variant:
            expected.append((60, 42))
        expected += [(1, 90), (1, 138), (1, 186)]
        if not lethal and not protected:
            expected += [(1, 186)] * (1 if hit else 60)
            expected += [(1, n) for n in range(170, 41, -16)]
            expected.append((150, 42))
    require(waits == expected, waits)
    require(p.get(vertex, 2) == (186 if lethal or protected else 42), "vertex X")
    require(order == ([(SITE, base), (STORE, base)] if hit else []), order)
    require(writes == ([(STORE, phys(base) + 0x6E0, 4, player)] if hit else []), writes)
    require(p.get(CONTROL + 0x654, 2) == (0 if lethal else 84 if hit else 100), "health")
    if hit:
        require(not p.get(FREE_CONTROLLER) and p.get(CONTROLLER_COUNT, 2) == 65, "capacity")
        if success:
            require(p.get(controller) == base and p.get(base + 8) == 0x8005ED88 and
                    p.get(base + 0x714) == x and p.get(base + 0x718) == (y + 216) << 8 and
                    p.get(base + 0x6E4) == (0x4000 if variant else 0x8000), "child")
        if not protected:
            require(p.get(base + 0x6E0) == player, "player publication")
            require(p.get(CONTROL + 8) == (0x800361E4 if lethal else 0x802F05F4),
                    "reaction entry")
        else:
            require(not p.get(CONTROL + 8), "store precedes action")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    for variant in (0, 1):
        for outcome in ("disabled", "miss"):
            cycle(rom, variant, outcome, True, False)
        for outcome in ("hit", "lethal"):
            for success, protected in ((True, False), (False, False), (False, True)):
                cycle(rom, variant, outcome, success, protected)
    print("Earth 802F071C: 16 wall-spike cases passed")
