"""Exercise paired transfers, projectile ownership and class-100 stores in the US ROM."""
from argparse import ArgumentParser

from unicorn import (UC_ERR_READ_PROT, UC_ERR_WRITE_PROT, UC_HOOK_CODE,
                     UC_PROT_EXEC, UC_PROT_READ, UcError)
from unicorn.mips_const import UC_MIPS_REG_0, UC_MIPS_REG_PC, UC_MIPS_REG_RA

from engine_contracts import (ARGS, CONTROLLER_COUNT, CURRENT, FREE_ACTOR, FREE_CONTROLLER,
                              OBJECT, PARENT, POOL, ROW, STACK, STRIDE, phys)
from layout import read_rom, require
from traces.actors.trace_effect_ownership import ACTIVE, BUSY, CLONE, DISPATCH, FLOOR, PAL_ACTIVE, REFS, TOP, fixture
from traces.combat.trace_partner_reload import CHILD, LINK, PARTNER
from traces.stages.trace_prison_intro import ACTOR_POOL, RESOURCE, payload

DETACHED, PIN, DROP, TRAIL = 0x80045774, 0x80045C10, 0x800476C0, 0x80048228
INSTALL, CONTACT, EXIT, RELEASE = 0x80032CD4, 0x8002BA04, 0x80028564, 0x8001C424
REMOVE, FOLLOW, COLOR, XZ, XY = 0x80024B00, 0x8004817C, 0x80044964, 0x80060E68, 0x80061220
ROOM_Y = 0x80047734
# Class 0x100 clone call, first store, pass of first hit, action table index.
CASES = {
    DETACHED: (0x80045968, 0x8004598C, 30, 19),
    PIN: (0x80045CF0, 0x80045D1C, 0, 20),
    DROP: (0x800478B0, 0x800478D0, 0, 16),
    TRAIL: (0x8004848C, 0x800484B8, 13, 12),
}


def setup(rom, entry, mirror):
    kind, file_id = (27, "93") if entry in (DETACHED, PIN) else (29, "96")
    p = fixture(rom)
    p.put(FLOOR, 0x80380000)
    p.put(0x8009A910, 9)
    p.put(p.get(0x800A0324 + 4*kind), RESOURCE)
    p.cpu.mem_write(phys(RESOURCE), bytes(payload(rom, file_id)))
    # DETACHED runs through the parent and the actual partner constructor.
    p.put(POOL + 8, 0x80045A0C if entry == DETACHED else entry)
    p.put(POOL + 0x6DA, 1, 2)
    actor = p.run(0x800281A0, args=(RESOURCE, 0, RESOURCE, 1))[0]
    require(actor == ACTOR_POOL, "source")
    p.put(actor + 0x78, kind, 2)
    p.put(actor + 0x2C, 0x50000)
    p.put(actor + 0x30, 0x40000)
    p.put(actor + 0x34, 0x200)
    p.put(actor + 0x8C, 0x10 if mirror else 0, 2)
    p.put(0x802C1AC0, PARENT)
    p.put(0x802E73DC, OBJECT)
    p.put(PARENT + 0x6E0, OBJECT)
    p.put(OBJECT + 0x2C, 0x21000)
    p.put(0x80290998, 1)
    p.put(0x801AE580, 1, 1)
    p.put(0x800C2568, ROW)
    p.put(ROW + 4, 0x440)
    p.put(ROW + 0xC, 2)
    p.put(ROW + 0x18, 0x1800, 2)
    return p, p.get(0x800AF340 + 4*kind)


def position(entry, mirror):
    return {
        DETACHED: (0x22E00 if mirror else 0x1F200, 0xFFFF8000, 0x1FF),
        PIN: (0x40600 if mirror else 0x5FA00, 0x3C000, 0x1FF),
        DROP: (0x50200 if mirror else 0x4FE00, 0x34200, 0x1FF),
        TRAIL: (0x22400 if mirror else 0x1FC00, 0x35400, 0x1FF),
    }[entry]


def exercise(rom, entry, mirror=False, *, supply="full", outcome="hit", floor="found"):
    p, table = setup(rom, entry, mirror)
    call, first, issue, index = CASES[entry]
    effect = CHILD if entry == DETACHED else POOL
    target = POOL + 4*STRIDE if entry == DETACHED else CHILD
    if supply != "full":
        # Leave room for 800456C8, the parent's effect and its XZ child.
        p.put(target - STRIDE if entry == DETACHED else FREE_CONTROLLER, 0)
        target = 0
    if supply == "protected":
        p.cpu.mem_protect(0, 0x1000, UC_PROT_EXEC | UC_PROT_READ)
    elif supply == "full":
        p.cpu.mem_protect(0, 0x1000, UC_PROT_EXEC)
    if floor != "found":
        p.put(0x80290998, 0)
        p.put(ROW - 0xB4, 0x300)
        if floor == "protected":
            p.cpu.mem_protect(phys(ROW) - 0x1000, 0x1000, UC_PROT_EXEC)
    # No video frame loop. Supply sound, contact and view-exit results.
    stubs = {0x80064C18: 0, 0x80065200: 31, 0x80064FA4: 31, 0x80064D08: 0,
             0x80064D78: 0, 0x80064B98: 0, 0x80035088: int(outcome == "miss")}
    sites = (first, first + 4, first + 12)
    requests, stores, rows, strikes = [], [], [], []
    cleanup, models, followers = [], [], []

    def observe(cpu, pc, *_):
        c = p.get(CURRENT)
        if pc == INSTALL:
            require(entry == DETACHED and p.reg(ARGS[0]) == CHILD and p.reg(ARGS[1]) == DETACHED
                    and not p.get(LINK) and p.get(PARTNER + 4) == CHILD, "handoff")
        elif pc == DETACHED:
            require(c == CHILD and p.get(CHILD + 0x6E0) == PARTNER and
                    p.get(PARTNER + 0x102, 2) == 0x200, "inherited attachment texture")
        elif pc == CONTACT:
            strikes.append(p.reg(ARGS[0]))
        elif pc == CLONE:
            if p.reg(UC_MIPS_REG_RA) != call + 8:
                return
            require(c == effect and p.reg(ARGS[0]) == 0x100 and p.get(ACTIVE), "impact setup")
            requests.append((step, p.get(FREE_CONTROLLER)))
        elif pc in sites or pc == ROOM_Y:
            op = p.get(pc)
            base = p.reg(UC_MIPS_REG_0 + (op >> 21 & 31))
            value = p.reg(UC_MIPS_REG_0 + (op >> 16 & 31))
            address = (base + (op & 0xFFFF)) & 0xFFFFFFFF
            if pc == ROOM_Y:
                require(op >> 26 == 0x23, "word load")
                rows.append(address)
            else:
                require(op >> 26 == 0x2B, "word store")
                stores.append((pc, address, value))
        elif pc in (COLOR, XZ, XY):
            xyz = tuple(p.get(c + i) for i in (0x6F4, 0x6F8, 0x6FC))
            models.append((pc, xyz))
            if entry == TRAIL and pc == XZ:
                require(c == POOL and cleanup[-1] == (step, EXIT), "same-pass controller reuse")
        elif pc == FOLLOW:
            followers.append((step, p.get(c + 0x6E0), p.get(FREE_ACTOR)))
        elif c == effect and (not cleanup or cleanup[-1][1] != EXIT):
            if pc == RELEASE:
                require(p.reg(ARGS[0]) == 0x200, "effect texture")
            if pc == REMOVE:
                require(p.reg(ARGS[0]) == PARTNER, "effect actor")
            cleanup.append((step, pc))

    for site in (INSTALL, DETACHED, CONTACT, CLONE, *sites, ROOM_Y, COLOR, XZ, XY, FOLLOW,
                 REMOVE, RELEASE, EXIT):
        p.cpu.hook_add(UC_HOOK_CODE, observe, begin=site, end=site)

    fault = None
    try:
        for step in range(150):
            stubs[CONTACT] = 0x8000 if outcome == "hit" or outcome == "late" and step >= 16 else 0
            p.run(DISPATCH, stubs=stubs, count=150000)
            if not p.get(ACTIVE) and p.get(CONTROLLER_COUNT, 2) == int(entry == DETACHED):
                break
        else:
            raise ValueError(("still running", hex(entry), outcome))
    except UcError as ex:
        fault = ex.errno, p.reg(UC_MIPS_REG_PC)
    if entry == DROP:
        require(rows == [ROW + (4 if floor == "found" else -0xB4)], ("floor address", rows))
        if floor == "protected":
            require(fault == (UC_ERR_READ_PROT, ROOM_Y) and not requests and not strikes
                    and not p.get(ACTIVE), "load before construction")
            return
    count = 40 if outcome == "miss" and entry == PIN else 4 if outcome == "late" else 1
    indices = [20, 21] + [22]*38 if count == 40 else [index]*count
    if entry == PIN and supply == "protected":
        indices = []
    require(strikes == [p.get(table + 4*i) for i in indices], ("contact selectors", strikes))
    xyz = position(entry, mirror)
    issued = outcome != "miss" or entry in (PIN, DROP)
    if outcome == "late":
        issue += 3
        target += STRIDE
    if entry == DROP and outcome == "miss":
        issue += 1
    require(requests == ([(issue, target)] if issued else []), ("requests", requests))
    expected = [(pc, target + 0x6F4 + 4*i, xyz[i]) for i, pc in enumerate(sites)] if issued else []
    if supply == "protected":
        require(fault == (UC_ERR_WRITE_PROT, first) and stores == expected[:1] and
                not cleanup and p.get(ACTIVE) and p.get(BUSY, 2), "fault before cleanup")
        return
    require(not fault and stores == expected, ("impact writes", fault, stores, expected))
    if issued and not target:
        require(tuple(p.get(i) for i in (0x6F4, 0x6F8, 0x6FC)) == xyz,
                "writable low payload")
    if issued and target:
        require((COLOR, xyz) in models and (XY, xyz) in models, ("XYZ transfer", models))
        if floor == "found":
            require((XZ, (xyz[0], 0x44000, xyz[2])) in models, "ground projection")
    order = [RELEASE, REMOVE, EXIT] if entry == TRAIL else [REMOVE, RELEASE, EXIT]
    require([pc for _, pc in cleanup] == order and not p.get(BUSY, 2)
            and not p.get(ACTIVE), ("cleanup", cleanup))
    if entry == PIN:
        require(p.get(OBJECT + 0x2C) == (xyz[0] if outcome == "hit" else 0x21000), "player X")
    if entry == TRAIL and target and issued:
        require(followers[-1] == (issue, PARTNER, PARTNER), ("inherited free slot", followers))
        if outcome == "late":
            require(followers[0] == (15, PARTNER, PARTNER + 0x118), "third miss trail")
    require(p.get(REFS, 2) == 1 + len(followers), "retained palette references")


def scarcity(rom):
    # Exercise the same constructor from 80048228 before the first wait.
    for mode in ("normal", "palette", "actor", "texture"):
        p, _ = setup(rom, TRAIL, False)
        if mode == "palette":
            p.put(PAL_ACTIVE, 0, 2)
        elif mode == "actor":
            p.put(FREE_ACTOR, 0)
        elif mode == "texture":
            p.put(FLOOR, p.get(TOP) - 0x200)
        p.cpu.mem_protect(0, 0x1000, UC_PROT_EXEC)
        p.run(DISPATCH, count=150000)
        live = mode in ("normal", "palette")
        require(p.get(CONTROLLER_COUNT, 2) == p.get(BUSY, 2) == int(live), "constructor exit")
        require(p.get(ACTIVE) == (PARTNER if live else 0), "constructor list")
        if mode == "palette":
            require(not p.get(REFS, 2) and p.get(PARTNER + 0x9E, 2) == 0xFF80,
                    "zero handle still installs a selector")
        else:
            require(p.get(REFS, 2) == 1 and p.get(REFS - 4) == RESOURCE + 0x2E670 and
                    p.get(REFS + 2, 2) == 0x140, "palette acquired before later failures")
        if mode == "texture":
            require(p.get(POOL + 0x6E0) == PARTNER == p.get(FREE_ACTOR) and
                    p.get(PARTNER + 0x9C, 2) == 0x23, "temporary slot after release")
        elif mode == "actor":
            require(not p.get(POOL + 0x6E0), "no source after failed pop")


def constructors(rom):
    for entry in (0x80046F74, 0x80047160):
        for width, height in ((0, 0), (0, 20), (30, 0), (30, 20)):
            p, _ = setup(rom, TRAIL, True)
            # Contradict the inherited slot's position, including a Z
            # whose decrement wraps, and guard the optional output.
            slot = STACK + 0x30
            p.put(POOL + 0x6F4, 0x1234)
            p.put(POOL + 0x6F8, 0x2345)
            p.put(POOL + 0x6FC, 0)
            p.put(STACK + 0x10, height)
            p.put(STACK + 0x14, slot)
            p.put(STACK + 0x18, 0x2E66C)
            p.put(slot, 0xAAABBBCC)
            _, _, writes = p.run(entry, args=(29, 6, 126, width), count=150000, watch=(slot, slot+4))
            expected = (0x1234, 0x2345, 0xFFFFFFFF) if entry == 0x80046F74 else (0x50000, 0x40000, 0x1FF)
            require(tuple(p.get(PARTNER + i) for i in (0x2C, 0x30, 0x34)) == expected and
                    p.get(PARTNER + 0x8C, 2) == 0x50, "position and inherited facing")
            if width and height:
                require(writes == list(range(4)) and p.get(slot) == 0x200 and
                        p.get(PARTNER + 0x9C, 2) == 0x200 and p.get(BUSY, 2), "texture output")
            else:
                require(not writes and p.get(slot) == 0xAAABBBCC and
                        p.get(PARTNER + 0x9C, 2) == 0x23 and not p.get(BUSY, 2), "default texture")


def no_partner(rom):
    stubs = {0x80064C18: 0, 0x80065200: 31, 0x80064FA4: 31,
             0x80064D08: 0, 0x80064D78: 0, 0x80064B98: 0}
    for mode in ("controller", "actor", "texture"):
        for protected in (False, True):
            p, _ = setup(rom, DETACHED, False)
            if mode == "controller":
                p.put(FREE_CONTROLLER, 0)
            elif mode == "actor":
                p.put(FREE_ACTOR, 0)
            else:
                p.put(FLOOR, p.get(TOP) - 0x200)
            p.run(DISPATCH, stubs=stubs, count=200000)
            require(not p.get(LINK), ("unexpected publication", mode))
            if mode == "controller":
                require(p.get(0x680) == POOL, "failed clone store")
            if protected:
                p.cpu.mem_protect(0, 0x1000, UC_PROT_EXEC)
            else:
                # A controlled second indirection through the low page.
                p.put(4, 0)
                p.put(0x6E0, 0)
                p.put(0x98, RESOURCE)
            p.run(DISPATCH, stubs=stubs, count=200000)
            try:
                p.run(DISPATCH, 0x80044B7C, stubs=stubs, count=200000)
            except UcError as exc:
                require(protected and exc.errno == UC_ERR_READ_PROT and
                        p.reg(UC_MIPS_REG_PC) == 0x80045ABC, ("partner owner load", mode))
            else:
                require(not protected and not p.get(CURRENT) and
                        p.get(0x6E4) == RESOURCE + p.get(RESOURCE + 0x118),
                        ("null controller at second animation", mode))


def main():
    args = ArgumentParser(description=__doc__)
    args.add_argument("rom")
    rom = read_rom(args.parse_args().rom)
    scarcity(rom)
    constructors(rom)
    no_partner(rom)
    for entry in CASES:
        for mirror in (False, True):
            for supply in ("full", "empty", "protected"):
                exercise(rom, entry, mirror, supply=supply)
        if entry == DROP:
            exercise(rom, entry, outcome="miss", floor="before")
            exercise(rom, entry, floor="protected")
        else:
            exercise(rom, entry, outcome="miss")
        print(f"{entry:08X} impact and lifecycle probes passed")
    exercise(rom, TRAIL, outcome="late")


if __name__ == "__main__":
    main()
