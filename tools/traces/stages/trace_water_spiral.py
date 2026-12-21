"""Bounded stock slices for Water. Synthetic actors, controller and arena."""
import argparse
from struct import unpack_from

from unicorn.mips_const import UC_MIPS_REG_A0, UC_MIPS_REG_S1, UC_MIPS_REG_SP, UC_MIPS_REG_V1

from engine_contracts import CURRENT, FREE_ACTOR, PARENT, POOL, Probe, SENTINEL, STACK, STRIDE, phys
from layout import read_rom, require
from traces.stages.trace_water_level import PLAYER, RESOURCES, TRIGGERS, geometry, stage
from traces.stages.trace_water_startup import callbacks, chain, payload

AREA = 0x802F2E78
ACTIVE = 0x80111C98
WAIT = 0x80028794
FRAME = STACK - 0xC0
ARENA = 0x80385000
ACTORS = 0x8010BD20


def startup(rom, tables):
    p = Probe(rom)
    p.run(0x80028280, 0x800282F4)
    for mode in (6, 7):
        callbacks(p, mode)

    # Minimum progress after the frame loop's wait for two ticks. Check
    # the real subtraction before the signed test and expiry handling.
    p.put(SENTINEL, PARENT)
    p.put(PARENT + 0x6DA, 30, 2)
    for visit in range(1, 11):
        p.put(0x802ECD44, 2, 2)
        p.reg(UC_MIPS_REG_V1, SENTINEL)
        p.run(0x80028664, 0x8002868C)
        require(p.get(PARENT + 0x6DA, 2) == 30 - 3*visit, "delay arithmetic")

    # No free controllers. Each level request fails, but the scanner still
    # selects row 16 before it can suspend. File 74 is the non-six geometry.
    p = stage(rom, tables)
    require(len(tables[2]) == 8 * 184, "moving actor count")
    p.put(0x802E8228, 97)
    p.run(0x802ED7A8, WAIT)
    require(p.get(AREA) == TRIGGERS + 16*60, "scanner did not select initial area")
    rows = [unpack_from(">15i", tables[3], i*60) for i in range(97)]
    targets = [(i, t[8], t[9]) for i, t in enumerate(rows) if t[6] & 0xCFF0 == 0x8030]
    require(targets == [(2, 16, 0), (17, 20, 1), (18, 19, 2)], "unexpected level redirects")
    for _, i, mode in targets:
        target = TRIGGERS + i*60
        require(p.get(target + 4) == rows[i][1] + 16 and 32 <= rows[i][4] <= 1152
                and 0 < rows[i][3] <= 1366, "initial area bounds")
        maximum = p.get(0x802F2C64 + 4*mode)
        require(maximum == (1152, 1152, 1136)[mode], "mode maximum")
        p.put(target + 16, maximum)

    # Use the resident spawn and overlap routines. Widen each patrol box
    # by ten 16-unit steps to either side, and fill all three dynamic areas.
    checks = {i for i, t in enumerate(rows) if t[6] & 0xCFF0 in (0x8040, 0x8050)}
    for i in (76, 78, 79, 83, 84, 87, 88, 89):
        p.put(TRIGGERS + i*60 + 12, rows[i][3] + 320)
        checks.add(i)
    p.put(0x8009A910, 2)
    for selector in range(6):
        p.put(0x802C18F8, selector, 2)
        p.run(0x8003BF4C, args=(PLAYER,))
        for i in checks:
            hit = p.run(0x80034B6C, args=(PLAYER, TRIGGERS + i*60))[0]
            require(hit == 0, ("spawn overlap", selector, i))


def fixture(rom, tables):
    p = stage(rom, tables)
    p.cpu.mem_write(phys(RESOURCES), payload(rom, "75"))
    p.put(0x802E82B8, RESOURCES)
    p.put(0x80111ECC, ARENA)
    p.run(0x80024520)
    return p


def population(rom, tables, available):
    p = fixture(rom, tables)
    p.run(0x80028280, 0x800282F4)
    p.put(POOL + (available - 1)*STRIDE, 0)
    p.put(CURRENT, PARENT)
    p.reg(UC_MIPS_REG_SP, STACK)
    # Two scene actors and the player. Model the player link and position.
    for i in range(3):
        actor = p.run(0x800245A4)[0]
        require(actor == ACTORS + i*0x118, "actor allocation order")
        p.run(0x80024650, args=(actor, ACTIVE))
    p.put(0x802E73DC, actor)
    p.put(0x802C1AC0, PLAYER)
    p.put(PLAYER + 0x6E0, actor)
    p.put(0x8009A910, 2)
    p.run(0x8003BF4C, args=(actor,))

    # No texture groups. Use file 74's moving records, a blank image
    # table, and fixed-size reservations with the preloaded file 75.
    p.put(0x802C1790, 0x80306600)
    p.put(0x80291C04, 8)
    p.put(0x80111FF0, 0x80368000)
    p.cpu.mem_write(0x368000, bytes(tables[2]))
    p.put(0x80291C10, 0x80366000)
    p.put(0x802E8228, 97)
    p.put(0x80111ECC, RESOURCES - 8)
    stubs = {0x80065CE0: 0x7000, 0x80065D64: 0, 0x8000322C: 0,
             0x8001BF70: 0, 0x8001C528: 0x90, 0x8001C2B4: 9}
    p.run(0x802ED0F8, stubs=stubs, count=50000)
    nodes = chain(p, p.get(PARENT))
    require(len(nodes) == min(available, 30), "setup requests")
    entries = [p.get(child + 8) for child in nodes]
    require(entries[-9:] == [0x802ED7A8] + [0x80036964]*8, "scanner then eight moving")
    if available < 10:
        require(0x802EF784 not in entries, "unexpected spiral")
        return
    require(entries[-10] == 0x802EF784, "spiral immediately precedes scanner")

    # Run allocation prefixes, not an entire dispatch. Charge the emitter
    # early by skipping its wait(4), then stop after its actor insertion.
    expected = 3
    demand = {0x802F1314: 1, 0x80039564: 1, 0x80038ACC: 9, 0x802ED7A8: 0, 0x80036964: 1}
    for entry, child in zip(entries, nodes):
        if entry not in demand:
            continue
        p.put(CURRENT, child)
        p.reg(UC_MIPS_REG_SP, child + 0x628)
        if entry == 0x80039564:
            p.run(entry, 0x800398CC, stubs={WAIT: 0})
        else:
            p.run(entry, WAIT, stubs=stubs, count=100000)
        expected += demand[entry]
        require(p.get(FREE_ACTOR) == ACTORS + expected*0x118, ("actor demand", hex(entry)))
    require(p.get(AREA) == TRIGGERS + 16*60, "missing first area")
    require(expected == (11 if available == 10 else 29), "startup occupancy")
    p.put(CURRENT, nodes[-10])
    p.reg(UC_MIPS_REG_SP, STACK)
    return p


def spiral(rom, tables):
    population(rom, tables, 9)
    population(rom, tables, 10)
    p = population(rom, tables, 65)
    owner = p.get(CURRENT)
    cursor = p.get(0x80111ECC)
    p.run(0x802EF784, WAIT)
    require(p.reg(UC_MIPS_REG_A0) == 30 and p.get(0x80111ECC) == cursor + 0xBC8,
            "arena use and initial delay")
    p.put(AREA, 0)
    p.run(0x802EF804, WAIT)
    require(p.reg(UC_MIPS_REG_A0) == 30, "repeat on absent area")
    p.put(AREA, TRIGGERS + 16*60)
    # Model palette and texture returns. On texture failure stop at exit,
    # then replay the post-wait entry with success. No actor intervenes.
    p.run(0x802EF804, 0x80028564, stubs={0x8001C81C: 0x91, 0x8001C2B4: 0xFFFFFFFF})
    actor = ACTORS + 29*0x118
    require(p.get(FREE_ACTOR) == actor, "failed texture consumed an actor")
    p.run(0x802EF804, WAIT, stubs={0x8001C81C: 0x91, 0x8001C2B4: 12})
    require(p.get(FREE_ACTOR) == actor + 0x118 and p.get(owner + 0x6E0) == actor
            and p.get(actor + 0x7C) == actor + 0x108 and p.get(actor + 0x98) == RESOURCES
            and p.get(actor + 0x8C, 2) == 0x40, "initial actor state")
    model = FRAME + 0x18
    faces, points, velocities, angles, radii = (p.get(FRAME + off) for off in range(108, 141, 8))
    require(p.get(model) == 40 and p.get(model + 4) == faces and p.get(model + 0x39, 1) == 4,
            "stack model")
    for i in range(40):
        values = tuple(p.get(faces + i*36 + off, 2) for off in (6, 14, 22, 30, 32, 34))
        require(values == (12, 17, 0, 9, 0x909, 0x900), "face metadata")
    for tick in range(1, 17):
        p.run(0x802EF9A8 if tick == 1 else 0x802EFA10, WAIT, count=50000)
        require(p.get(actor + 0x98) == model and p.get(actor + 0x8C, 2) == 0x80
                and p.reg(UC_MIPS_REG_A0) == 2 and p.get(FRAME + 100) == tick, "model loop")
        active = [i for i in range(40) if p.get(points + i*8 + 2, 2) != 3000]
        require(active == list(range(tick//4)), "particle activation")
        if tick == 4:
            angle, radius = p.get(angles, 2), p.get(radii, 2)
        if tick == 5:
            require(p.get(angles, 2) == angle + 112 and p.get(radii, 2) == radius - 8,
                    "angle and radius step")
    require(p.get(velocities + 2, 2) == p.get(points + 2, 2) == 0xFFFE, "vertical step")
    p.put(AREA, TRIGGERS + 20*60)
    p.put(p.get(AREA) + 16, 32)
    p.run(0x802EFA10, WAIT)
    require(p.get(model + 44) == p.get(p.get(AREA)) and p.get(points + 2, 2) == 3000
            and p.get(velocities + 2, 2) == 0, "area change and particle reset")


def hazards(rom, tables):
    # Force the later switch condition and vary only the incoming s1.
    for incoming in (0x42, 0x9100):
        p = fixture(rom, tables)
        p.reg(UC_MIPS_REG_S1, incoming)
        p.put(0x802F2E90, 1)
        p.run(0x802EFD78, 0x802F0144, stubs={WAIT: 0, 0x8001C81C: 0x91})
        require(p.get(STACK - 304 + 212) == 0x91 and
                p.get(ACTORS + 0x9E, 2) == (incoming - 128) & 0xFFFF, "palette source")
    # Low memory is mapped in this harness. Detect attempted stores only.
    for start, end in ((0x802EF938, 0x802EF960), (0x802F00E8, 0x80024650)):
        p = fixture(rom, tables)
        p.put(FREE_ACTOR, 0)
        p.put(0x7C, 0)
        p.run(start, end)
        require(p.get(0x7C) == 0x108, "unchecked bounds store")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    tables = geometry(rom)
    startup(rom, tables)
    spiral(rom, tables)
    hazards(rom, tables)
    print("Water startup, 40 spiral faces, 16 updates, area change and forced hazards passed")


if __name__ == "__main__":
    main()
