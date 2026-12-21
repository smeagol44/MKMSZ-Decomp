"""Run a bounded stock Fire encounter with injected positions and move entry.

See docs/campaigns/omega/11/omega11-collision.md and docs/campaigns/omega/12/omega12-collision.md.
The setup injects scene state without a full boot or input replay.
The pressure experiment stops at a failed child allocation, before its first use.
"""
from argparse import ArgumentParser
from collections import Counter
from struct import pack, unpack_from

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import (
    UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_A2, UC_MIPS_REG_PC,
    UC_MIPS_REG_SP, UC_MIPS_REG_V0, UC_MIPS_REG_V1,
)

from engine_contracts import (
    CONTROLLER_COUNT, CURRENT, FREE_ACTOR, FREE_CONTROLLER, POOL, SENTINEL, STRIDE, Probe, phys,
)
from layout import read_rom, require
from traces.audio.trace_geometry_sound import payload

CLONE, DISPATCH, WAIT = 0x8002830C, 0x80028610, 0x80028794
FREEZE, CORE, FIRST, STORE = 0x8005A7B4, 0x8002BADC, 0x8002DC54, 0x8002DC64
EMITTER, PARTICLE, TRAIL = 0x8003FDD0, 0x8003FC04, 0x8005A198
PLAYER, PLAYER_ACTOR, EXTRA = 0x802C1AC0, 0x802E73DC, 0x802ECD44
TEXTURE_TOP, FLOOR = 0x800BF2FC, 0x801AE478
MASK = 0xFFFFFFFF
# Sound positioning, presentation, display idle, upload enqueue and drain.
# Leave both resource allocators and their callers intact.
STUBS = {0x80064FA4: 64, 0x80064C18: 0, 0x80064D78: 0, 0x80064D08: 0,
         0x80000A48: 0, 0x8001D6EC: 0, 0x8001D7F0: 0}


def count_reachable(p, head, base, stride, size):
    seen = set()
    while head:
        require(base <= head < base + stride * size and (head - base) % stride == 0
                and head not in seen, ("invalid pool link", hex(head)))
        seen.add(head)
        head = p.get(head)
    return len(seen)


class EmptyPool(Exception):
    """The collision effect received no controller."""


def setup_fire(rom):
    p = Probe(rom)
    # Keep the test stack outside the texture area and the loaded tables.
    p.reg(UC_MIPS_REG_SP, 0x80340000)
    p.run(0x80028280)
    p.run(0x80024520)
    p.put(0x8009A910, 5)
    p.put(0x802C18F8, 5, 2)
    p.put(0x800EED78, 4, 2)
    p.put(0x802C1BB4, 600)
    p.put(0x8009A944, 600)
    p.put(0x800C11E4, 0x800B3A54)
    p.put(0x801AE720, MASK)
    p.put(0x8009A9C8, 0)
    for slot, address, file_id in ((0x800C25B4, 0x801B0000, "21"), (0x80291C10, 0x80210000, "87")):
        p.put(slot, address)
        p.cpu.mem_write(phys(address), payload(rom, file_id))
    # Mirror the wall and floor links from scene_link_tables, using file 41
    # in private memory. The one floor's points have no moving-record peers.
    scene = 0x80260000
    data = payload(rom, "41")
    magic, walls = unpack_from(">II", data)
    floor_count = 8 + walls * 60
    floors = unpack_from(">I", data, floor_count)[0]
    moving = unpack_from(">I", data, floor_count + 4 + floors * 184)[0]
    require((magic, walls, floors, moving) == (0x112233, 3, 1, 0), "Fire scene")
    p.cpu.mem_write(phys(scene), data)
    p.put(0x802C0D58, walls)
    p.put(0x802E729C, scene + 8)
    p.put(0x80290998, floors)
    p.put(0x800C2568, scene + floor_count + 4)
    p.fill(0x800C2458, walls, 1)
    p.fill(0x801AE580, floors, 1)
    p.run(0x8001C98C, count=80000)
    p.run(0x8001C4E8)
    for file_id in ("40", "5D"):
        p.cpu.mem_write(0x304000, payload(rom, file_id))
        p.run(0x80002DC8, args=(0x80304000,), stubs=STUBS, count=500000)
    require(p.get(FLOOR) == 0x803AC858 and p.get(TEXTURE_TOP) == 0x80400000, "image slots")
    return p


def place(p, actor, owner, x):
    for offset in (0x2C, 0x38):
        p.put(actor + offset, x * 256 & MASK)
        p.put(actor + offset + 4, 54 * 256)
    p.put(owner + 0x6B4, 54 * 256)


def x_position(p, actor):
    x = p.get(actor + 0x2C)
    return ((x + 2**31) % 2**32 - 2**31) >> 8


def motion(p, actor):
    # Execute the prologue, first actor, rotation and real integration.
    # Stop before projection and restore the interrupted caller's registers.
    p.put(0x80303000, actor)
    saved = p.cpu.context_save()
    p.run(0x80017F80, 0x80018398, args=(0, 0x80303000))
    p.cpu.context_restore(saved)


def encounter(rom, player_x, enemy_x, delay=1, seed=(23, 697), extra=2, verbose=False, draft=None):
    p = setup_fire(rom)
    first, second, store = FIRST, 0x8002DF84, STORE
    if draft:
        p.cpu.mem_write(phys(CORE), draft)
        # Do not arm stock PC hooks inside a differently sized function.
        # Find the two clone calls by target. Verify the first count store
        # still uses v1 before relying on it as the stopping condition.
        jal = (3 << 26) | ((CLONE >> 2) & 0x3FFFFFF)
        first, second = [CORE + i for i in range(0, len(draft), 4)
                         if unpack_from(">I", draft, i)[0] == jal]
        store = first + 16
        require(p.get(first + 8) == 0x00401821 and p.get(store) == 0xAC620680,
                "trial child register or count store")
    p.run(0x80015E44, args=seed)
    p.run(0x8002ECF4, stubs=STUBS, count=50000)
    player, hero = p.get(PLAYER), p.get(PLAYER_ACTOR)
    require(p.get(hero + 0x78, 2) == 4 and p.get(hero + 0xD8) == 108, "player")
    # Selected launches from 80065428 and 800108FC in creation order.
    # No pool truncation or filler processes. A clone inserts at the head.
    for kind, pc in ((0x50, 0x800653B0), (0x50, 0x8003BE94), (0x17, 0x8004DBF0),
                     (0x15, 0x80072800), (0x70, 0x80071500)):
        require(p.run(CLONE, args=(kind, pc))[0], "initial process")
    p.run(0x80032CD4, args=(player, FREEZE))
    p.put(player + 0x6DA, delay * (extra + 1) + 1, 2)
    place(p, hero, player, player_x)
    left = player_x < 0
    if left:
        p.put(hero + 0x8C, p.get(hero + 0x8C, 2) | 16, 2)
    p.put(0x800BF2EE, 16, 2)
    boss = rival = None
    calls = Counter()
    samples = {}
    contact, states = [], []
    empty = False

    def observe(cpu, pc, *_):
        nonlocal boss, rival
        if not boss and pc == 0x8007CB84 and p.get(p.get(CURRENT) + 8) == 0x800039AC:
            boss = p.get(CURRENT)
            rival = p.get(boss + 0x6E0)
            require((p.get(boss + 0x6D8, 2), p.get(rival + 0x78, 2), p.get(boss + 0x654, 2),
                     p.get(rival + 0x2C), p.get(rival + 0x30)) ==
                    (2, 12, 332, 61 * 256, -54 * 256 & MASK), "stock spawn")
            # This is the only intervention in the stock spawn or enemy AI.
            place(p, rival, boss, enemy_x)
            p.put(0x8009A944, 600 if left else -600 & MASK)
        if pc in (FREEZE, first, EMITTER, PARTICLE, TRAIL, second):
            calls[pc] += 1
        if pc == CORE and p.get(CURRENT) == player:
            calls[CORE] += 1
        if pc == store and not p.reg(UC_MIPS_REG_V1):
            raise EmptyPool
        if pc == first:
            contact.append((x_position(p, hero), x_position(p, rival)))
        elif pc == EMITTER:
            node = p.get(CURRENT)
            require(p.get(node + 0x684) == boss and p.get(node + 0x680) == 5, "emitter owner")
            samples[node] = (p.get(rival + 0x2C), (p.get(rival + 0x30) - 0x3C00) & MASK,
                             p.get(rival + 0x34))
        elif pc == 0x8003FE28 and not p.reg(UC_MIPS_REG_V0):
            calls["checked misses"] += 1
        elif pc == 0x8003FE3C:
            node = p.get(CURRENT)
            child = p.reg(UC_MIPS_REG_V0)
            if child:
                require(tuple(p.get(child + offset) for offset in (0x6F4, 0x6F8, 0x6FC)) ==
                        samples[node], "snapshot changed across waits")

    p.cpu.hook_add(UC_HOOK_CODE, observe)
    peak = 0
    for tick in range(1, delay + 16):
        p.put(EXTRA, extra, 2)
        try:
            p.run(DISPATCH, stubs=STUBS, count=300000)
        except EmptyPool:
            empty = True
            require(not p.get(FREE_CONTROLLER) and p.get(CONTROLLER_COUNT, 2) == 65 and
                    count_reachable(p, p.get(SENTINEL), POOL, STRIDE, 65) == 65, "controller pool")
            require(calls[EMITTER] + 1 == calls[first] and calls[second] == 0, "clone route")
            peak = 65
            break
        peak = max(peak, p.get(CONTROLLER_COUNT, 2))
        if rival:
            # Order at 80013200..8001322C and later in the frame loop.
            for actor in (hero, rival):
                p.run(0x80024BA8, args=(actor, 0xFFFFF000, 4096))
            for actor in (hero, rival):
                motion(p, actor)
            states.append((tick, x_position(p, hero), x_position(p, rival), calls[CORE],
                           calls[first], calls[EMITTER], calls[PARTICLE], p.get(CONTROLLER_COUNT, 2)))
            if verbose:
                print(tick, x_position(p, hero), x_position(p, rival), calls[CORE], calls[first],
                      p.get(CONTROLLER_COUNT, 2))
    require(boss and calls[TRAIL] == calls[FREEZE] == 1, "attack entry")
    free_actors = count_reachable(p, p.get(FREE_ACTOR), 0x8010BD20, 0x118, 80)
    require(free_actors and p.get(TEXTURE_TOP) > p.get(FLOOR), "other pools")
    result = (calls[first], empty)
    if not draft:
        print(f"x=({player_x},{enemy_x}) delay={delay} seed={seed} extra={extra} "
              f"contacts={calls[first]} emitters={calls[EMITTER]} particles={calls[PARTICLE]} "
              f"peak={peak} freeActors={free_actors} last={contact[-1:]} empty={empty}")
    return result, states, contact, peak, free_actors, calls[second], calls["checked misses"]


def pair(rom, draft):
    """Construct a Fire player and type-12 opponent without running the opponent AI."""
    p = setup_fire(rom)
    if draft:
        p.cpu.mem_write(phys(CORE), draft)
    services = {**STUBS, 0x80080F4C: 0, 0x8007F19C: 0, 0x80064EC8: 0, 0x80080D40: 0}
    p.put(0x8009A944, 0)
    p.run(0x8002ECF4, stubs=services, count=50000)
    player, hero = p.get(PLAYER), p.get(PLAYER_ACTOR)
    boss = p.run(CLONE, args=(0x71, 0x80071B20))[0]
    p.put(CURRENT, boss)
    p.put(boss + 0x6FC, 12)
    p.put(boss + 0x6E0, 0x21)
    p.run(0x80071B20, 0x8007CB84, stubs=services, count=50000)
    p.reg(UC_MIPS_REG_SP, 0x80340000)
    p.put(CURRENT, player)
    rival = p.get(boss + 0x6E0)
    place(p, hero, player, 0)
    return p, services, player, hero, boss, rival


def forward_contact(world, x, y, angle, facing):
    """Synthetic class-1 query. Observe translations before the first corner of each hull."""
    p, _, player, hero, boss, rival = world
    p.put(CURRENT, player)
    place(p, rival, boss, -x if facing else x)
    p.put(hero + 0xAE, angle, 2)
    p.put(hero + 0x8C, facing, 2)
    # Distinct, nonzero depths distinguish the source and target translations.
    p.put(hero + 0x34, 3 << 8)
    p.put(rival + 0x34, (-5 << 8) & MASK)
    descriptor = 0x803F0400
    p.cpu.mem_write(phys(descriptor), pack(">hhhhHHHH", 50, y, 100, 108, 1, 0, 0, 0))
    require(p.get(player + 0x6D8, 2) == 1 and p.get(boss + 0x6D8, 2) == 2,
            "forward query prerequisites")

    # The six extra words precede the corner transforms. The two nine-point
    # spans at +0..+8F still hold the transformed corners and their mean.
    attack, defense = 0x802C1078, 0x800EECD8
    expected, observed = [], []
    for base, actor in ((attack, hero), (defense, rival)):
        p.fill(base + 0x90, 12, 0x55)
        xyz = unpack_from(">iii", p.cpu.mem_read(phys(actor + 0x2C), 12))
        expected.append((base, (xyz[0] >> 8, (xyz[1] >> 8) - 216, xyz[2] >> 8)))

    def before_corner(uc, pc, *_):
        base = p.reg(UC_MIPS_REG_A1)
        if base in (attack, defense):
            observed.append((base, unpack_from(">iii", p.cpu.mem_read(phys(base + 0x90), 12))))

    hook = p.cpu.hook_add(UC_HOOK_CODE, before_corner, begin=0x80070ECC, end=0x80070ECC)
    try:
        answer = p.run(CORE, args=(descriptor, 1), count=120000)[0]
    finally:
        p.cpu.hook_del(hook)
    require(observed == expected, ("forward translations", observed, expected))
    regions = ((0x802E7278, 16), (0x80111DD0, 16), (attack, 156),
               (defense, 156), (0x80111F08, 144), (0x802C16C8, 144))
    return answer, tuple(bytes(p.cpu.mem_read(phys(a), n)) for a, n in regions)


def compare_forward(rom, draft):
    stock, trial = pair(rom, None), pair(rom, draft)
    results = Counter()
    for y in (-108, 8):
        for angle in (0, 0x100, 0x400, 0x800, 0xFBA):
            for facing in (0, 16):
                for x in (0, 5, 32, 46, 64, 80, 180):
                    case = x, y, angle, facing
                    reference = forward_contact(stock, *case)
                    require(forward_contact(trial, *case) == reference, ("forward contact", case))
                    results[y, reference[0]] += 1
    require(results == {(-108, 0x8000): 56, (-108, 0x4000): 14,
                        (8, 0x8000): 60, (8, 0x4000): 10}, dict(results))
    print("PASS: 140 synthetic player queries, translation order, six geometry ranges and both outcomes")


def compare_flags(rom, draft):
    """Stop on entry to 80034964, before the callee can overwrite the arguments."""
    for code in (None, draft):
        for flags in (0, 1, 0xA581, 0x5242):
            p, _, player, hero, boss, rival = pair(rom, code)
            p.put(CURRENT, player)
            place(p, rival, boss, 5)
            p.put(hero + 0x8C, 0, 2)
            p.put(hero + 0xAE, 0, 2)
            descriptor = 0x803F0400
            p.cpu.mem_write(phys(descriptor), pack(">hhhhHHHH", 50, -108, 100, 108, 1, 0, flags, 0))
            p.run(CORE, 0x80034964, args=(descriptor, 0), count=120000)
            args = tuple(p.reg(r) for r in (UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_A2))
            require(args == (boss, p.reg(UC_MIPS_REG_SP) + 0x34, flags), ("80034964 arguments", args))
    print("PASS: four synthetic non-query contacts pass the target, variant slot and strike flags")


def reverse_contact(world, x, y, angle, facing):
    p, _, player, hero, boss, rival = world
    p.put(CURRENT, boss)
    place(p, rival, boss, x)
    p.put(rival + 0xAE, angle, 2)
    p.put(rival + 0x8C, facing, 2)
    # Synthetic dimensions. Query mode returns before damage and response.
    descriptor = 0x803F0400
    p.cpu.mem_write(phys(descriptor), pack(">hhhhHHHH", 50, y, 100, 108, 1, 0, 0, 0))
    require(p.get(boss + 0x6D8, 2) == 2 and p.get(PLAYER) == player and
            not (p.get(hero + 0x64) & 0x100), "reverse query prerequisites")
    answer = p.run(CORE, args=(descriptor, 1), count=120000)[0]
    # Compare both bound pairs, both groups of nine transformed points
    # and both hulls. Include a separate comparison for the return code.
    regions = ((0x802E7278, 16), (0x80111DD0, 16), (0x800EEC30, 144),
               (0x800C1270, 144), (0x80111F08, 144), (0x802C16C8, 144))
    return answer, tuple(bytes(p.cpu.mem_read(phys(a), n)) for a, n in regions)


def compare_reverse(rom, draft):
    stock, trial = pair(rom, None), pair(rom, draft)
    results = Counter()
    for y in (-108, 8):
        for angle in (0, 0x100, 0x400, 0x800, 0xFBA):
            for facing in (0, 16):
                for x in (-180, -80, -64, -46, -32, -5, 0, 5, 32, 46, 64, 80, 180):
                    case = x, y, angle, facing
                    reference = reverse_contact(stock, *case)
                    require(reverse_contact(trial, *case) == reference, ("reverse contact", case))
                    results[y, reference[0]] += 1
    require(results == {(-108, 0x4000): 130, (8, 0x8000): 110, (8, 0x4000): 20},
            ("query controls", results))
    print("PASS: 260 synthetic opponent queries, six geometry ranges and both outcomes")


def ice_blast(rom, separation, draft=None):
    """Exercise the ordinary tier gate and the separate tagged-source contact."""
    p, services, player, hero, boss, rival = pair(rom, draft)
    place(p, rival, boss, separation)
    p.put(boss + 0x6DA, 5000, 2)  # isolate the hit from AI decisions
    p.put(player + 0x63C, rival)
    p.put(player + 0x640, boss)
    p.put(boss + 0x6AA, 0, 2)
    require(p.get(0x800B1088) == 0x8005A9AC and p.get(0x800B108C) == FREEZE, "HP record")
    require(p.get(0x800B0F40) == 0x8004A304 and p.get(0x800B0F44) == 0x80049C34, "LP record")
    require(p.get(player + 0x656, 2) >= 128, "sufficient meter")
    p.put(0x8011200C, 20000)
    require(p.run(0x8005A9AC)[0] == 0x4000, "Fire rejects Freeze on Contact")
    require(p.get(0x8011200C) == 3350 and p.run(0x80074FBC, args=(3350,))[0] == 6, "Fire cap")
    require(p.run(0x8004A304)[0] == 0x8000, "ground Ice Blast eligible")
    p.run(0x80032CD4, args=(player, 0x8004AB84))
    events = []

    def record(cpu, pc, *_):
        c = p.get(CURRENT)
        if pc == CORE:
            a = p.get(c + 0x6E0)
            events.append(("contact", tick, p.get(c + 0x6D8, 2), p.get(a + 0x72, 2)))
        elif pc == EMITTER:
            require(p.get(c + 0x684) == boss and p.get(c + 0x688) == (-0x3C00 & MASK), "owner")
            events.append(("emitter", tick, p.get(c + 0x680)))
        elif pc == 0x8004CBC4:
            events.append(("launch", tick, p.get(hero + 0x72, 2)))
        elif pc in (0x8004BB64, 0x8004B82C):
            a = p.get(c + 0x6E0)
            require(p.get(c + 0x6D8, 2) == p.get(a + 0x72, 2) == 0x700, "projectile")
            require(p.get(c + 0x63C) == rival and p.get(c + 0x640) == boss, "projectile links")
            require(a == p.get(player + 0x714) and not p.get(player + 0x648), "actor handoff")
            events.append(("child", tick, pc))

    for pc in (CORE, EMITTER, 0x8004CBC4, 0x8004BB64, 0x8004B82C):
        p.cpu.hook_add(UC_HOOK_CODE, record, begin=pc, end=pc)
    for tick in range(1, 12):
        p.put(EXTRA, 2, 2)
        p.run(DISPATCH, count=300000, stubs=services)
        node = p.get(SENTINEL)
        while node:
            if p.get(node + 0x6D8, 2) == 0x700:
                motion(p, p.get(node + 0x6E0))
            node = p.get(node)
    return events, p.get(boss + 0x654, 2)


def comparison(rom):
    """Build an excluded C trial. Run it only in fresh, isolated CPU models."""
    from pathlib import Path
    from struct import iter_unpack
    from tempfile import TemporaryDirectory

    import native
    from workbench import goal

    folder = Path("experiments/omega11")
    name = "func_8002BADC"
    prior = native.OUT
    try:
        with TemporaryDirectory() as tmp:
            native.OUT = Path(tmp)
            row = dict(scope="global", start=f"{CORE:08X}", name=name)
            links = native.symbols_for(row, [r for r in native.records() if r["name"] != name])
            links += (folder / "collision.ld").read_text()
            body = dict(native.compile_unit("trial", "-O2", folder / "global_8002BADC.c"))[name]
            draft = native.link(name, body, CORE, links, "-O2")
    finally:
        native.OUT = prior
    stock = goal(rom, "global", CORE, 0x8002E00C)

    def calls(data):
        return [word for word, in iter_unpack(">I", data) if word >> 26 == 3]

    require(len(draft) <= len(stock) and calls(stock) == calls(draft), "trial layout or JAL targets")
    print(f"Collision trial only: {len(draft)}/{len(stock)} bytes, {len(calls(stock))} ordered calls")
    return draft


def projectile_cases(rom, draft):
    # Near contact comes from the temporarily tagged player. Farther
    # contact uses the separate projectile actor installed one pass later.
    for x, impact in ((40, 7), (160, 7), (300, 10), (520, None), (700, None)):
        events, hp = ice_blast(rom, x)
        require(hp == 332 and events[0] == ("contact", 7, 1, 0x700), "initial contact")
        early = impact == 7
        require(events[1] == ("launch", 7 if early else 8, 0), "tag restoration")
        require(events[2] == ("child", 7 if early else 8, 0x8004BB64 if early else 0x8004B82C),
                "staged actor")
        require([e for e in events if e[0] == "emitter"] ==
                ([("emitter", impact, 8)] if impact else []), "impact through pass eleven")
        if not early:
            require(events[3] == ("contact", 9, 0x700, 0x700), "flight")
        if draft:
            require(ice_blast(rom, x, draft) == (events, hp), ("comparison", x))
    print("PASS: Fire tier and meter, Ice Blast handoff and five projectile routes")


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    parser.add_argument("--verbose", action="store_true")
    parser.add_argument("--compare", action="store_true", help="also compile and compare the excluded C draft")
    args = parser.parse_args()
    rom = read_rom(args.rom)
    draft = comparison(rom) if args.compare else None
    projectile_cases(rom, draft)
    if draft:
        compare_reverse(rom, draft)
        compare_forward(rom, draft)
        compare_flags(rom, draft)
    # Deliberately start the higher-tier action even though the stock
    # recognizer rejected it. This is a scheduling test, not an input route.
    for case, expected in (
        ((818, 854), (15, True)),
        ((818, 853), (2, False)),
        ((818, 855), (2, False)),
        ((-680, -715), (2, False)),
        ((-680, -716), (15, True)),
        ((-680, -717), (15, True)),
        ((-680, -718), (15, True)),
        ((-680, -719), (15, True)),
        ((-680, -708, 6), (15, True)),
        ((-680, -716, 1, (1, 2)), (4, False)),
    ):
        stock = encounter(rom, *case, verbose=args.verbose)
        require(stock[0] == expected, case)
        if draft:
            require(encounter(rom, *case, draft=draft) == stock, ("pressure comparison", case))
    if draft:
        print("PASS: ten conditional contact and pool traces agree through their stopping points")


if __name__ == "__main__":
    main()
