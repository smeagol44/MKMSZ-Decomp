"""Stock strike and encounter probes. See docs/campaigns/omega/13/omega13-collision.md.

All positions, actions, inputs and strike records are synthetic. Keep the
stock Fire setup from trace_fire_freeze. No full boot or input route.
"""
from argparse import ArgumentParser
from struct import pack, unpack_from

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import (
    UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_A2, UC_MIPS_REG_RA, UC_MIPS_REG_SP, UC_MIPS_REG_V0,
)

from clone_stores import CASES, Case, check as check_stores
from engine_contracts import CURRENT, POOL, phys
from layout import read_rom, require
from traces.stages.trace_fire_freeze import CLONE, CORE, MASK, comparison, forward_contact, pair, place, reverse_contact

INSET, INPUT, ACTION, PROJECT = 0x8002E2C0, 0x80034888, 0x80034964, 0x80034F80
BLOCKED, UNBLOCKED = 0x8000, 0x4000


def check_calls(rom):
    # Exhaustive raw-word search, including unaligned matches. This cannot
    # rule out a pointer constructed at runtime or compressed data.
    jal = (3 << 26) | ((PROJECT >> 2) & 0x3FFFFFF)
    callers = (0x8002C87C, 0x8002C8B4, 0x8002DB2C, 0x8002DB70)
    require(all(unpack_from(">I", rom, pc - 0x80000400 + 0x1000)[0] == jal for pc in callers)
            and rom.count(pack(">I", jal)) == len(callers)
            and pack(">I", jal - (1 << 26)) not in rom and pack(">I", PROJECT) not in rom,
            "review additional projected point callers")


def check_excluded(rom, draft):
    # Compare linked words locally, without assuming equal function lengths.
    from workbench import goal

    for pc in (0x8002BFAC, 0x8002D0D8):
        expected = goal(rom, "global", pc, pc + 8)
        require(draft.count(expected) == 1 and draft.index(expected) % 4 == 0, "paired Y reload")

    # The excluded trial has two contiguous runs one word early in
    # the three-target path. Keep both as diagnostics, with no credit
    # for shifted bytes. Revisit the displacement on any improvement.
    for lo, hi in ((0x8002CE80, 0x8002D29C), (0x8002D2BC, 0x8002DC70)):
        expected = goal(rom, "global", lo, hi)
        require(draft[lo - CORE - 4:hi - CORE - 4] == expected,
                ("three-target geometry", hex(lo)))

    # Both clone tails have the same displacement from stock in this
    # draft. Require every relative store PC, including the delay slot.
    opcode = (3 << 26) | ((CLONE >> 2) & 0x3FFFFFF)
    sites = [CORE + i for i in range(0, len(draft), 4) if unpack_from(">I", draft, i)[0] == opcode]
    require(len(sites) == 2, "effect allocations")
    by_site = {case.site: case for case in CASES if case.scope == "global"}
    for pc, site in zip((0x8002DC54, 0x8002DF84), sites):
        case = by_site[pc]
        shift = site - pc
        require(shift == -4, "recheck branch stop after code changes")
        trial = Case("global", site, case.stop + shift,
                     tuple((addr + shift, off, value) for addr, off, value in case.stores))
        for head, protect in ((POOL, False), (0, False), (0, True)):
            check_stores(rom, case, head, protect)
            check_stores(rom, trial, head, protect, (CORE, draft))
    print("PASS: two shifted geometry spans, Y reload pairs and both clone tails with free, empty and protected empty pools")


def check_projection(rom, code):
    """Follow the last face, the first zero delta and transfers across calls."""
    callers = set()
    for forward, x, y, source_yaw, facing, target_yaw, seed, first_result in (
        (False, 112, 7, 0, 0, 0x400, 88, 1),
        (False, 68, 7, 0, 0, 0xC00, -88, 0),
        (True, 118, 0, 0, 16, 0x400, 112, 1),
        (True, 73, 0, 0x400, 0, 0xC00, -112, 0),
        # Miss forces both point loops to run to completion.
        (True, 180, -108, 0, 0, 0, 0, None),
    ):
        world = pair(rom, code)
        p, _, _, hero, _, rival = world
        p.put((rival if forward else hero) + 0xAE, target_yaw, 2)
        slot = p.reg(UC_MIPS_REG_SP) - 0xE0 - 0x20
        p.put(slot, 0x12345678)
        faces, entries, results, prior = [], [], [], []

        def observe(cpu, pc, *_):
            sp = p.reg(UC_MIPS_REG_SP)
            if pc == 0x80034EA8:  # after sw at 80034EA4 in normal_from_three_points
                require(sp + 0x28 == slot, "face frame")
                faces.append(p.get(slot))
            elif pc == PROJECT:
                require(sp - 0x20 == slot and len(faces) == 12, "projected point frame")
                entries.append(p.get(slot))
                callers.add(p.reg(UC_MIPS_REG_RA) - 8)
                if prior:
                    require(entries[-1] == prior[-1], "previous point's final direction")
            elif pc == 0x80034FD8:  # back from vector_normalize_q12_short
                require(sp + 0x20 == slot, "direction frame")
                if not prior and first_result is not None:
                    require(p.get(sp + 0x10, 12) == 0 and p.get(slot) == entries[0],
                            "normalizer changed the zero-vector destination")
                prior.append(p.get(slot))
            elif pc == 0x80035030:
                results.append(p.reg(UC_MIPS_REG_V0))

        hooks = [p.cpu.hook_add(UC_HOOK_CODE, observe, begin=pc, end=pc)
                 for pc in (0x80034EA8, PROJECT, 0x80034FD8, 0x80035030)]
        try:
            query = forward_contact if forward else reverse_contact
            result, data = query(world, x, y, source_yaw, facing)
        finally:
            for hook in hooks:
                p.cpu.hook_del(hook)

        # Face 5 uses vertices 3,2,6 in that order. The first edge is B-A.
        z2 = unpack_from(">i", data[3], 2 * 16 + 8)[0]
        z3 = unpack_from(">i", data[3], 3 * 16 + 8)[0]
        require(z2 - z3 == seed and faces[-1] == entries[0] == (seed & MASK), "edge seed")
        if first_result is None:
            require(results == [0] * 18 and result == 0x4000, "both loops")
        else:
            point, anchor = unpack_from(">iii", data[2]), unpack_from(">iii", data[5], 0x30)
            require(point[:2] == anchor[:2] and point[2] != anchor[2], "coincident XY only")
            require(results[0] == first_result and result == 0x8000, "first point vs final contact")
    if not code:
        require(callers == {0x8002C87C, 0x8002C8B4, 0x8002DB2C, 0x8002DB70}, "stock coverage")
    print("PASS: both directions, inherited stack halfwords, opposite first-point results and miss")


def check_links(rom, code):
    """Both non-query branches relink actor/controller pairs before testing block."""
    for forward, projectile in ((False, False), (True, False), (True, True)):
        p, _, player, hero, boss, rival = pair(rom, code)
        source, target = (player, boss) if forward else (boss, player)
        # For class 0x700, distinguish the source from the paired player.
        if projectile:
            source = p.run(CLONE, args=(0x700, 0x80071B20))[0]
            actor = 0x803F0800
            p.cpu.mem_write(phys(actor), bytes(p.cpu.mem_read(phys(hero), 0x118)))
            p.put(source + 0x6E0, actor)
            p.put(source + 0x63C, hero)
            p.put(source + 0x640, 0)
            p.put(player + 0x6AA, 0x302, 2)
            p.put(0x802E7DFC, 0xDEADBEEF)
            p.put(0x80291C08, 0x12345678)
        p.put(CURRENT, source)
        place(p, rival, boss, 5)
        for controller in (player, boss):
            p.put(controller + 0x63C, 0)
            p.put(controller + 0x640, 0)
        p.put(source + 0x6AA, 0x321, 2)
        descriptor = 0x803F0400
        p.cpu.mem_write(phys(descriptor),
                        pack(">hhhhHHHH", 50, -108 if forward else 8, 100, 108, 1, 0, 2, 0))
        p.run(CORE, ACTION if forward else INPUT, args=(descriptor, 0), count=120000)
        slot = p.reg(UC_MIPS_REG_SP) + 0x34
        args = tuple(p.reg(r) for r in (UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_A2))
        require((args == (boss, slot, 2) if forward else args[:2] == (slot, 2)), "block ABI")
        for controller, actor, other in ((player, rival, boss), (boss, hero, player)):
            require(p.get(controller + 0x63C) == actor and p.get(controller + 0x640) == other,
                    "reciprocal pairing")
        require(p.get(target + 0x6C4, 2) == 0x321, "source action snapshot")
        if projectile:
            require(p.get(source + 0x63C) == hero and not p.get(source + 0x640), "projectile pair")
            require(p.get(0x802E7DFC) == 0x8009F988 and p.get(0x80291C08) == 0x12345678,
                    "old actor link selected the input map")
    print("PASS: reciprocal links, action snapshot, flags and output pointers in both directions")


def check_flat_faces(rom, code):
    """A second, independent zero-vector case is the global normal buffer."""
    p, _, _, hero, boss, rival = pair(rom, code)
    place(p, rival, boss, 180)
    p.put(hero + 0x8C, 0, 2)
    p.put(hero + 0xAE, 0, 2)
    descriptor, normals = 0x803F0400, 0x80111F08
    for width, height, changed in ((100, 108, set(range(6))), (100, 0, {4, 5}),
                                   (0, 108, set()), (1, 108, set()), (2, 108, {0, 3})):
        p.cpu.mem_write(phys(descriptor), pack(">hhhhHHHH", 50, -108, width, height, 1, 0, 2, 0))
        p.fill(normals, 48, 0x5A)
        p.run(CORE, args=(descriptor, 1), count=120000)
        written = {i for i in range(6) if p.get(normals + i * 8, 6) != 0x5A5A5A5A5A5A}
        require(written == changed and all(p.get(normals + i * 8 + 6, 2) == 0x5A5A for i in range(6)),
                ("global face residue", width, height))
    print("PASS: five width and height controls for global face residue")


def check_block(rom):
    p, _, player, hero, boss, _ = pair(rom, None)
    p.put(CURRENT, boss)
    slot = 0x803F0400

    def check(entry, expected, variant, flags=2, target=boss):
        p.put(slot, 0xDEADBEEF)
        args = (slot, flags) if entry == INPUT else (target, slot, flags)
        result, _, writes = p.run(entry, args=args, watch=(slot, slot + 4))
        require(result == expected and writes == [0, 1] and p.get(slot) == (variant << 16 | 0xBEEF),
                ("variant halfword", hex(entry), args, result, writes, p.get(slot)))

    held = p.get(player + 0x638)
    for buttons in (0, 0x4000):
        p.put(held, buttons, 2)
        check(INPUT, UNBLOCKED, 0, 0)
    p.put(held, 8, 2)
    check(INPUT, BLOCKED, 0, 0)
    check(INPUT, BLOCKED, 0, 1)
    check(INPUT, UNBLOCKED, 0)
    p.put(held, 0x4008, 2)
    check(INPUT, BLOCKED, 1)
    for address, value, size in ((0x800C0938, 1, 2), (CURRENT, player, 4),
                                 (hero + 0x64, p.get(hero + 0x64) | 4, 4),
                                 (player + 0x6B4, p.get(hero + 0x30) + 1, 4)):
        old = p.get(address, size)
        p.put(address, value, size)
        check(INPUT, UNBLOCKED, 0)
        p.put(address, old, size)

    for action, result, variant in ((0x6FF, UNBLOCKED, 0), (0x700, BLOCKED, 0),
                                    (0x701, BLOCKED, 1), (0x702, UNBLOCKED, 0)):
        p.put(boss + 0x6AA, action, 2)
        for flags in (0, 2, 0xFFFF):
            check(ACTION, result, variant, flags)
    p.put(player + 0x6AA, 0x701, 2)
    check(ACTION, UNBLOCKED, 0, target=player)
    p.put(boss + 0x6AA, 0x701, 2)
    p.put(0x800C0938, 1, 2)
    check(ACTION, UNBLOCKED, 0)
    print("PASS: variant write width, Down before flag 2, action variants and disabling gates")


def check_inset(rom):
    p, _, player, _, _, rival = pair(rom, None)
    left, right = 0x803F0400, 0x803F0408
    for width, step in ((6, 0), (7, 0), (8, 1), (44, 8), (-1, -1), (-32768, -6144)):
        for flags in (0, 1, 2, 3):
            p.put(left, 0x12345678)
            p.put(right, 0xABCDEF01)
            p.put(left + 4, MASK)
            p.put(right + 4, 0)
            p.run(INSET, args=(left, right, width & MASK, flags))
            shift = step if flags & 1 else 0
            require(p.get(left + 4) == ((MASK + shift) & MASK) and p.get(right + 4) == (-shift & MASK)
                    and p.get(left) == 0x12345678 and p.get(right) == 0xABCDEF01, "inset")

    p.put(0x802C1900, rival)
    p.cpu.mem_write(phys(left), pack(">iiiiii", 0, 0, -120, 0, 16, 0))
    widths = []

    def observe(cpu, pc, *_):
        widths.append(p.reg(UC_MIPS_REG_A2))

    hook = p.cpu.hook_add(UC_HOOK_CODE, observe, begin=INSET, end=INSET)
    try:
        for action, lo, hi in ((0x210, -40, 48), (0x215, -40, 48), (0, -24, 32)):
            p.put(player + 0x6AA, action, 2)
            widths.clear()
            answers = [p.run(0x80066F94, args=(left, x & MASK, 0))[0] for x in (lo - 1, lo, hi, hi + 1)]
            require(answers == [0x4000, 0x8000, 0x8000, 0x4000], "inclusive horizontal overlap")
            require(widths == ([] if action else [44, 88] * 4), "pixel and fixed passes")
    finally:
        p.cpu.hook_del(hook)
    print("PASS: inset rounding, wrapping, inclusive encounter edges, two scales and both exceptions")


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    parser.add_argument("--compare", action="store_true", help="repeat core checks against excluded C")
    args = parser.parse_args()
    rom = read_rom(args.rom)
    check_calls(rom)
    check_block(rom)
    check_inset(rom)
    for code in ([None, comparison(rom)] if args.compare else [None]):
        if code:
            check_excluded(rom, code)
        check_projection(rom, code)
        check_links(rom, code)
        check_flat_faces(rom, code)


if __name__ == "__main__":
    main()
