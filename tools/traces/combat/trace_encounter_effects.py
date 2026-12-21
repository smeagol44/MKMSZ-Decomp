"""Exercise stock encounter effect launchers and attempted post-allocation accesses."""
import argparse
from struct import unpack_from

from unicorn import (UC_ERR_READ_PROT, UC_ERR_WRITE_PROT, UC_HOOK_CODE,
                     UC_PROT_EXEC, UC_PROT_READ, UcError)
from unicorn.mips_const import UC_MIPS_REG_0, UC_MIPS_REG_PC

from engine_contracts import ARGS, CURRENT, FREE_ACTOR, POOL, phys
from layout import read_rom, require
from traces.actors.trace_effect_ownership import ACTIVE, DISPATCH, FLOOR, MAKE, RESOURCES, fixture
from traces.stages.trace_prison_intro import ACTOR_POOL, RESOURCE, payload

ATTACK, SEQUENCE, EXIT = 0x8006D004, 0x8006D388, 0x80028564
PULSE, WAIT, PAN, SFX = 0x80001F8C, 0x80028794, 0x80065200, 0x80064C18
VELOCITY, SAMPLE = 0x80015FD8, 0x80015F28
COUNTER, COUNT, SLOT = 0x800B9BB0, 0x800C2402, POOL + 0x6E0
SUBJECT, PARTS, BANK = 0x80302000, 0x80310000, 0x80330000
X, Y = 0x50000, 0x20000


def setup(rom, stage, mirror, free, page):
    p = fixture(rom)
    p.put(0x800A0318, 0)  # accessory absent
    p.put(0x8009A910, stage)
    p.put(0x802C1900, SUBJECT)
    p.put(SUBJECT+0x2C, X)
    p.put(SUBJECT+0x30, Y)
    p.put(SUBJECT+0x8C, 0x10 if mirror else 0, 2)
    p.put(0x802ECD70, PARTS)
    p.put(PARTS+0x2B4, 321)
    p.put(PARTS+0x2B8, (-121) & 0xFFFFFFFF)
    p.put(0x801114F0 if stage == 3 else 0x802E6E50, BANK)
    p.cpu.mem_write(phys(BANK), bytes(payload(rom, "51" if stage == 3 else "55")))
    p.cpu.mem_write(phys(RESOURCE), bytes(payload(rom, "27")))
    if free == 0:
        p.put(FREE_ACTOR, 0)
    elif free == 1:
        p.put(ACTOR_POOL, 0)
    p.put(0x8C, 0x1234, 2)
    p.put(0x2C, 0xBEEF)
    if page != "rw":
        p.cpu.mem_protect(0, 4096, UC_PROT_EXEC | (UC_PROT_READ if page == "r" else 0))
    return p


def exercise(p, start, expected, fault):
    events = []

    def observe(cpu, pc, size, data):
        a, b, x, y = map(p.reg, ARGS)
        if pc == MAKE:
            require(not p.get(SLOT), "new group")
            events.append((pc, a, b, x, y, p.get(RESOURCES)))
        elif pc == WAIT:
            child = p.get(POOL)
            require(p.get(RESOURCES) == RESOURCE and p.get(child+8) == 0x80037CA0 and
                    p.get(child+0x714) == p.get(child+0x718) == 1, "shake after restore")
            events.append((pc, a, p.get(COUNT, 1)))
        elif pc in (PAN, VELOCITY, SFX, PULSE):
            events.append((pc, a))
        else:
            word = p.get(pc)
            opcode = word >> 26
            base = p.reg(UC_MIPS_REG_0 + (word >> 21 & 31))
            value = p.reg(UC_MIPS_REG_0 + (word >> 16 & 31))
            require(base == p.get(SLOT) and p.get(RESOURCES) ==
                    (BANK if start == SEQUENCE else RESOURCE), "slot and bank at access")
            events.append((pc, opcode, base + (word & 65535),
                           value if opcode == 0x2B else value & 65535 if opcode == 0x29 else 0))

    for site in (MAKE, WAIT, SFX, PAN, PULSE, VELOCITY, 0x8006D1D0, 0x8006D1E0,
                 0x8006D4C4, 0x8006D4CC, 0x8006D4D4, 0x8006D5A8, 0x8006D5B0, 0x8006D5B8):
        p.cpu.hook_add(UC_HOOK_CODE, observe, begin=site, end=site)
    # Let the real constructor, actor and controller allocators run.
    # No child dispatch between rows. Force no random render flips.
    try:
        p.run(start, EXIT, stubs={WAIT: 0, SFX: 0, PAN: 31, SAMPLE: 0x12000+1233},
              count=750000)
    except UcError as ex:
        require(fault == ex.errno and p.reg(UC_MIPS_REG_PC) == expected[-1][0] and
                not p.get(SLOT), ("unexpected fault", ex, hex(p.reg(UC_MIPS_REG_PC))))
    else:
        require(not fault and p.get(RESOURCES) == RESOURCE, "exit state")
    require(events == expected, ("order", events, expected))


def attack(rom, mirror, free, page, count=0):
    p = setup(rom, 8, mirror, free, page)
    p.put(COUNTER, count, 1)
    offset = 0x8A00 - ((321*0x70) & ~255)
    x = X + (-offset if mirror else offset)
    y = Y + ((-121*0x70) & ~255) + 0x1200
    expected, fault = [], None
    if not count & 1:
        expected.append((MAKE, 16, BANK+0x46B8, x, y, BANK))
    if not count & 3:
        actor = ACTOR_POOL+0x118 if free > 1 else 0
        expected.extend([(MAKE, 3, RESOURCE+0x42D0, x, y, RESOURCE),
                         (VELOCITY, 0x12000), (0x8006D1D0, 0x2B, actor+0x14, 1234)])
        if not actor and page != "rw":
            fault = UC_ERR_WRITE_PROT
        else:
            expected.append((0x8006D1E0, 0x2B, actor+0x18, 0xFFFDE000))
    exercise(p, ATTACK, expected, fault)
    require(p.get(COUNTER, 1) == (count+1) & 255, "counter")
    if not count & 3 and not fault:
        require(p.get(actor+0x14) == 1234 and p.get(actor+0x18) == 0xFFFDE000, "motion")


def sequence(rom, stage, mirror, free, page):
    p = setup(rom, stage, mirror, free, page)
    earth = stage == 3
    table, size, site = ((0x800A4C98, 13, 0x8006D5A8) if earth else
                         (0x800A4CF0, 12, 0x8006D4C4))
    p.put(POOL+0x6F4, table)
    p.put(COUNT, size, 1)
    expected, fault = [(PULSE, 5)], None
    for i in range(size):
        n = size - i
        dx, dy, ticks = unpack_from(">hhH", p.cpu.mem_read(phys(table+6*(n-1)), 6))
        x, y = X + ((dx if mirror else -dx) << 8), Y + (dy << 8)
        actor = ACTOR_POOL + 0x118*i if i < free else 0
        expected.append((MAKE, 14, BANK+(0x41FC if earth else 0x46DC), x, y, BANK))
        expected.append((site, 0x25, actor+0x8C, 0))
        if not actor and page == "-":
            fault = UC_ERR_READ_PROT
            break
        expected.append((site+8, 0x29, actor+0x8C, 0x40 if actor else 0x234))
        if not actor and page == "r":
            fault = UC_ERR_WRITE_PROT
            break
        expected.extend([(site+16, 0x23, actor+0x2C, 0),
                         (PAN, x if actor else 0xBEEF), (SFX, 0xDB if earth else 0x228)])
        if earth and n == 3:
            expected.append((SFX, 0xDC))
        expected.append((WAIT, ticks, n))
    exercise(p, SEQUENCE, expected, fault)
    require(p.get(COUNT, 1) == (n if fault else 0), "wait before decrement")
    require(p.get(0x8C, 2) == (0x234 if not fault and free < size else 0x1234), "render")


def earth_reuse(rom, extra):
    """Run the real exit, poses, owners and dispatcher through the last row."""
    p = setup(rom, 3, True, 80, "-")
    poses = 0x80350000
    p.put(FLOOR, 0x80390000)
    p.cpu.mem_write(phys(poses), bytes(payload(rom, "50")))
    p.put(0x802E829C, poses)
    p.put(0x8010BCA0, PARTS)
    p.put(0x802E73DC, SUBJECT)  # player for the input map change
    actor = p.run(0x800245A4)[0]
    p.put(0x802C1900, actor)
    p.put(actor+0x7C, PARTS)
    p.put(actor+0x2C, X)
    p.put(actor+0x30, Y)
    p.put(actor+0x8C, 0x10, 2)
    p.put(actor+0x78, 0x1E, 2)
    p.run(0x80024650, args=(actor, ACTIVE))
    p.put(0x800C11CC, POOL)
    p.put(SLOT, actor)
    p.put(POOL+0x6DA, 1, 2)
    p.put(POOL+8, 0x8006B824)
    p.put(0x800A0318, 0)
    calls, removals, reused = [], [], []

    def observe(cpu, pc, size, data):
        a, b, x, y = map(p.reg, ARGS)
        if pc == MAKE:
            require(a == 14 and p.get(0x802C1900) == actor, "same anchor address")
            calls.append((step, p.get(COUNT, 1), x, y))
        elif pc == 0x80024B00 and a == actor:
            removals.append(step)
        elif pc == 0x8006D59C and p.get(p.get(CURRENT)+0x6E0) == actor:
            reused.append((step, p.get(actor+0x2C), p.get(actor+0x30), p.get(actor+0x8C, 2)))

    for pc in (MAKE, 0x80024B00, 0x8006D59C):
        p.cpu.hook_add(UC_HOOK_CODE, observe, begin=pc, end=pc)
    # Suppress XP and sound. Hold the WESS query at busy so that the
    # arena remains live throughout the test. No other game processes.
    stubs = {PAN: 31, SFX: 0, 0x8007EFA0: 3, 0x8002E104: 0,
             0x80081148: 0, 0x80080A88: 0, 0x80064EC8: 0}
    for step in range(355):
        p.put(0x802ECD44, extra, 2)
        p.run(DISPATCH, stubs=stubs, count=170000)
        if calls and not p.get(COUNT, 1):
            break
    require(len(calls) == 13 and not p.get(COUNT, 1), "sequence completed")
    start = calls[0][0]
    removal, second, last = [(130, 131, 139), (65, 66, 70), (52, 48, 51)][extra]
    require(removals == [start+removal], ("release", removals, start))
    require(calls[-2] == (start+second, 2, X+0x11300, Y+0xA00), "penultimate row")
    if extra < 2:
        require(reused == [(start+second, X+0x11300, Y+0xE200, 0x1060)], "reuse")
        require(calls[-1] == (start+last, 1, X+0x5F00, Y+0xD800), "new actor origin")
    else:
        require(not reused and calls[-1] == (start+last, 1, X+0xB400, Y-0xA00),
                "original actor origin")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    for mirror in (False, True):
        for page in ("rw", "r", "-"):
            for free in (0, 1, 80):
                attack(rom, mirror, free, page)
                for stage in (3, 4, 8):
                    sequence(rom, stage, mirror, free, page)
        for count in (1, 2, 3, 4, 255):
            attack(rom, mirror, 80, "rw", count)
    for extra in range(3):
        earth_reuse(rom, extra)
    print("82 effect cases and three Earth release schedules passed.")


if __name__ == "__main__":
    main()
