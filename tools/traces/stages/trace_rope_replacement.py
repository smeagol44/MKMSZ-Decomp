"""Exercise Earth rope ownership across two stock lift transitions."""
from argparse import ArgumentParser

from unicorn.mips_const import UC_MIPS_REG_SP

from engine_contracts import ARGS, CURRENT, FREE_ACTOR, STACK, Probe, phys
from layout import read_rom, require
from traces.stages.trace_rope_contact import TABLE, WORK, geometry

ACTIVE = 0x80111C98
ROPE = 0x80036964
LIFT = 0x802F1368


def replace(rom, record, start, end, spare):
    p = Probe(rom, "overlay_earth")
    p.run(0x80028280, 0x800282F4)
    p.reg(UC_MIPS_REG_SP, STACK)
    p.run(0x80024520)
    # Synthetic list order. Use the actual clone, actor and insertion paths.
    parent = p.run(0x8002830C, args=(0x15, 0x802F0B7C))[0]
    p.put(CURRENT, parent)
    old = p.run(0x8002830C, args=(0x180, ROPE))[0]
    p.put(CURRENT, old)
    p.put(old+0x714, 0)
    p.put(old+0x718, WORK)
    p.put(0x80111FF0, TABLE)
    p.cpu.mem_write(phys(TABLE), record)
    p.cpu.mem_write(phys(WORK), record)
    first = p.get(FREE_ACTOR)
    p.run(ROPE, 0x80036B5C, stubs={0x8001C528: 128})
    p.reg(UC_MIPS_REG_SP, STACK)
    require(first and p.get(ACTIVE) == first and p.get(first+0x98) == WORK,
            "original rope actor missing")
    # Hold the other actors outside the active list. This models pressure,
    # without claiming any combination of enemies can generate that pressure.
    for _ in range(79 - spare):
        require(p.run(0x800245A4)[0], "unexpected early exhaustion")
    expected = p.get(FREE_ACTOR)
    require(bool(expected) == bool(spare), "wrong free count")
    before = p.get(TABLE+0x42, 2)
    p.put(CURRENT, parent)
    p.run(start, end)
    sibling = p.get(parent)
    child = p.get(sibling)
    require(p.get(sibling+8) == LIFT and child == old and p.get(child+8) == ROPE,
            "unexpected controller reuse")
    require(p.get(TABLE+0x42, 2) == (before-0x1356) & 0xFFFF and
            p.get(child+0x714) == 0 and p.get(child+0x718) == WORK, "replacement inputs")
    require(p.get(ACTIVE) == first and p.get(FREE_ACTOR) == expected, "actor was released")
    # Schedule the replacement directly. Stop before lh 0x5C(a0).
    p.put(CURRENT, child)
    p.run(ROPE, 0x800246A4)
    require(p.reg(ARGS[0]) == expected and p.get(ACTIVE) == first and
            p.get(FREE_ACTOR) == 0, "unexpected replacement actor")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    records, = geometry(rom, ["35"])
    for site in [(0x802F0C3C, 0x802F0C94), (0x802F12F0, 0x802F1348)]:
        for spare in (0, 1):
            replace(rom, bytes(records[0]), *site, spare)
    print("Earth lift replacements passed at both sites with zero and one spare actor.")
