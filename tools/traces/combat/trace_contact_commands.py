"""Replay move recognition and both cold contact requests in partial stock scenes.

The environment, XP and pad samples are inputs. No writes to the command
history after initialization or forced actions. Only the separate reaction
test uses injected positions and a direct strike call.
See docs/campaigns/omega/12/omega12-contact.md for the omitted stage and hardware services.
"""
from argparse import ArgumentParser

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_RA, UC_MIPS_REG_S2, UC_MIPS_REG_S4, UC_MIPS_REG_S6

from engine_contracts import (
    ARGS, CONTROLLER_COUNT, CURRENT, FREE_ACTOR, FREE_CONTROLLER, POOL,
    SENTINEL, STRIDE, phys,
)
from layout import read_rom, require
from traces.stages.trace_fire_freeze import (
    CLONE, CORE, DISPATCH, EMITTER, EXTRA, FREEZE, PARTICLE, PLAYER, PLAYER_ACTOR, STUBS,
    comparison, count_reachable, motion, pair, place, setup_fire, x_position,
)

XP, INSTALL, EXIT = 0x8011200C, 0x80032CD4, 0x80028564
LP, HP, BLAST, LP_GATE, HP_GATE = 0x80049C34, FREEZE, 0x8004AB84, 0x8004A304, 0x8005A9AC
FLIGHT, IMPACT = 0x8004B82C, 0x8004BB64
# Same sound stubs as the paired XI Ice Blast test, plus the frame service
# immediately after dispatch. Stop before matrix installation and drawing.
SERVICES = {**STUBS, 0x80080F4C: 0, 0x8007F19C: 0, 0x80064EC8: 0, 0x80080D40: 0,
            0x800019C8: 0}


def scene(rom, stage, xp, draft):
    p = setup_fire(rom)
    if draft:
        p.cpu.mem_write(phys(CORE), draft)
    p.put(0x8009A910, stage)
    p.put(0x802C18F8, 1 if stage == 7 else 5, 2)
    p.put(0x800EEC1C, 1)
    if stage == 5:
        p.run(0x80016D1C)
    p.put(0x8009A914, 2)
    p.put(0x802C1BB4, 600)
    p.put(0x8009A8E8, 256)
    p.put(0x80111E48, 0xFFFF0000)
    p.put(0x802C1A04, 1, 2)
    p.put(0x8009A944, 0)
    p.run(0x8002EC78, stubs=SERVICES, count=50000)
    player, hero = p.get(PLAYER), p.get(PLAYER_ACTOR)
    require(p.get(hero + 0x78, 2) == 4 and p.get(player + 0x656, 2) == 166, "player")
    if stage == 7:
        # Test Characters index 10. Model the file services using the
        # already loaded file 21. Stop before presentation and overlay call.
        p.put(0x800C1F64, 10)
        row = 0x8009AC0C + 10 * 28
        require([p.get(row + i) for i in (0, 4, 8, 16)] == [0x800C25B4, 0x21, 0, 12], "row")
        saved = p.cpu.context_save()
        p.run(0x80065668, 0x80065BBC,
              stubs={**SERVICES, 0x80065CE0: 0, 0x8006643C: 0x801B0000, 0x80065D64: 0})
        p.cpu.context_restore(saved)
        child = p.get(SENTINEL)
        require(p.get(child + 8) == 0x80071B20 and p.get(child + 0x6FC) == 12 and
                not p.get(0x800EEC1C) and p.get(0x802C1A04, 2), "positive debug branch")
    else:
        for kind, pc in ((0x50, 0x800653B0), (0x50, 0x8003BE94),
                         (0x15, 0x80072800), (0x70, 0x80071500)):
            require(p.run(CLONE, args=(kind, pc))[0], "stage process")
        p.put(0x800EEC1C, 0)
    require(p.run(CLONE, args=(0x17, 0x8004DBF0))[0], "separation")
    p.put(XP, xp)
    saved = p.cpu.context_save()
    p.run(0x800145D8, 0x800147DC)  # default remap and event stack
    p.cpu.context_restore(saved)
    p.put(0x802C100A, 1, 2)
    p.put(0x802ECE18, 2, 2)
    for a in (0x802C0C20, 0x801AF3B0, 0x802C1018):
        p.put(a, 1)
    # Persistent camera bases in the frame loop before the input slice.
    p.reg(UC_MIPS_REG_S4, 0x80111DF0)
    p.reg(UC_MIPS_REG_S6, 0x80111E64)
    p.reg(UC_MIPS_REG_S2, 0x80111E68)
    p.run(0x80012F54, 0x80012F70)
    return p, player, hero


def run(rom, stage, walk, high, xp, draft=None):
    p, player, hero = scene(rom, stage, xp, draft)
    if high:
        samples = [0] * 26 + [0x4000, 0x2000, 0, 0x2000, 0x2080] + [0x80] * 32
    else:
        samples = [0] * 6 + [0x2000] * walk + [0] * 3 + [0x4000, 0x2000, 0x2040]
    events, requests, pending, live = [], [], {}, {}
    boss = rival = None
    peak = 0

    def observe(_, pc, *_args):
        nonlocal boss, rival
        c = p.get(CURRENT)
        if pc == 0x8007CB84:
            if p.get(c + 8) == 0x800039AC:
                boss, rival = c, p.get(c + 0x6E0)
                require(p.get(c + 0x6D8, 2) == 2 and p.get(rival + 0x78, 2) == 12, "opponent")
            return
        if pc == CLONE:
            callback = p.reg(ARGS[1])
            if callback == EMITTER and CORE <= p.reg(UC_MIPS_REG_RA) < 0x8002E00C:
                free = count_reachable(p, p.get(FREE_CONTROLLER), POOL, STRIDE, 65)
                actors = count_reachable(p, p.get(FREE_ACTOR), 0x8010BD20, 0x118, 80)
                require(free and free + p.get(CONTROLLER_COUNT, 2) == 65, "controller reserve")
                requests.append((tick, p.get(c + 0x6D8, 2), free, actors,
                                 x_position(p, hero), x_position(p, rival)))
            elif c not in live or callback != PARTICLE:
                return
            slot = p.get(FREE_CONTROLLER)
            require(slot and slot not in pending and slot not in live, "expected free slot")
            pending[slot] = callback
            return
        if pc in (PARTICLE, EMITTER):
            if c not in pending:
                return
            require(pending.pop(c) == pc, "child identity")
            if pc == EMITTER:
                require(p.get(c + 0x684) == boss and p.get(boss + 0x6E0) == rival and
                        p.get(c + 0x680) == (5 if high else 8) and
                        p.get(c + 0x688) == 0xFFFFC400, "owner and count")
            live[c] = pc
        elif pc == EXIT:
            if c not in live:
                return
            live.pop(c)
        elif pc == INSTALL:
            if p.reg(ARGS[1]) not in (LP, HP):
                return
            require(p.reg(ARGS[0]) == player, "event owner")
        events.append((pc, tick, c, p.get(player + 0x656, 2)))

    for pc in (0x8007CB84, CLONE, EMITTER, PARTICLE, EXIT, INSTALL, 0x8003C9B4, 0x8003C870,
               0x8004A0E0, 0x80049E60, 0x80049D14, LP_GATE, HP_GATE, LP, BLAST, HP, FLIGHT, IMPACT):
        p.cpu.hook_add(UC_HOOK_CODE, observe, begin=pc, end=pc)
    for tick, sample in enumerate(samples + [0] * 70):
        for _ in range(2):
            p.run(0x80015950, stubs={0x800707B4: sample})
        p.run(0x800130F0, 0x80014220, count=600000, stubs=SERVICES)
        for actor in (hero, rival):
            if actor:
                motion(p, actor)
        node = p.get(SENTINEL)
        while node:
            if p.get(node + 0x6D8, 2) == 0x700:
                motion(p, p.get(node + 0x6E0))
            node = p.get(node)
        peak = max(peak, p.get(CONTROLLER_COUNT, 2))
    return requests, events, peak, p.get(XP), pending, live


def fire_reaction(rom, draft):
    """A stock kind-12 descriptor in a controlled non-query encounter."""
    p, _, player, hero, boss, rival = pair(rom, draft)
    p.put(CURRENT, boss)
    place(p, rival, boss, 5)
    table = p.get(0x800AF340 + 4 * p.get(rival + 0x78, 2))
    strike = p.get(table + 12 * 4)
    require(strike == 0x800B0090 and p.get(strike + 8, 2) == 0x2915 and
            p.get(0x800A1190 + 4 * 0x29) == 0x80058A3C, "Fire strike")
    require(p.get(player + 0x654, 2) == 166 and
            p.run(CORE, args=(strike, 0), count=120000)[0] == 0x8000, "real strike")
    require(p.get(player + 0x654, 2) == 126 and p.get(player + 0x63C) == rival and
            p.get(player + 8) == p.get(player + 0x6F0) == 0x80058A3C, "reaction install")
    # Park the attacker only after collision, for one scheduler pass.
    p.put(boss + 0x6DA, 5000, 2)
    events = []

    def observe(_, pc, *_args):
        node = p.get(CURRENT)
        if pc == 0x8003FD30:
            require(p.get(node + 0x680) == 7 and p.get(node + 0x684) == player, "live emitter")
        elif pc != PARTICLE:
            require(node == player, "reaction owner")
        events.append(pc)

    route = [0x80058A3C, 0x800321D0, 0x8003FD30, PARTICLE]
    for pc in route:
        p.cpu.hook_add(UC_HOOK_CODE, observe, begin=pc, end=pc)
    p.put(EXTRA, 2, 2)
    p.run(DISPATCH, stubs=SERVICES, count=300000)
    require(events == route, ("reaction events", events))


def clone_command(rom, last_use):
    p, player, hero = scene(rom, 5, 3350, None)
    p.put(0x800B7580, 400)  # clock reaches 383 on the LP pass
    p.put(0x80111FD4, last_use)
    events = []

    def observe(_, pc, *_args):
        if pc == 0x80059690:
            require(p.reg(ARGS[0]) == 4 and p.get(0x800A14E0 + 4 * 4) == 0x80059750, "selector")
        if pc == 0x80059750:
            require(p.get(CURRENT) == player and p.get(player + 0x6F0) == pc, "clone owner")
        if pc == 0x800598BC:
            child = p.get(CURRENT)
            require(p.get(child + 0x6D8, 2) == 0x204 and
                    all(p.get(child + i) == p.get(player + i) for i in (0x63C, 0x640)), "links")
        events.append(pc)

    route = [0x8004A22C, 0x8003CF8C, 0x80059690, 0x80059750, 0x800598BC]
    for pc in route:
        p.cpu.hook_add(UC_HOOK_CODE, observe, begin=pc, end=pc)
    for sample in [0] * 6 + [0x4000, 0x8000, 0x8040]:
        for _ in range(2):
            p.run(0x80015950, stubs={0x800707B4: sample})
        p.run(0x800130F0, 0x80014220, count=600000, stubs=SERVICES)
        motion(p, hero)
    accept = 383 - last_use >= 320
    require(p.get(0x802C0CE8) == 383 and p.get(0x80111FD4) == (383 if accept else last_use) and
            p.get(player + 0x656, 2) == (70 if accept else 166), "cooldown")
    require(events == (route if accept else route[:1]), ("clone events", events))


def verify(rom, draft):
    fire_reaction(rom, None)
    if draft:
        fire_reaction(rom, draft)
    for last_use in (63, 64):
        clone_command(rom, last_use)
    print("PASS: Fire strike 12 to reaction 29 hex, Ice Clone at 319 and 320 ticks")
    for stage, walk, high, xp in ((5, 35, False, 20000), (5, 70, False, 20000),
                                  (5, 0, True, 20000), (7, 0, True, 20000), (7, 0, True, 3350)):
        result = run(rom, stage, walk, high, xp)
        requests, events, peak, final_xp, pending, live = result
        log = [e[0] for e in events]
        prefix = [0x8003C870 if high else 0x8003C9B4, 0x8004A0E0]
        prefix += [0x80049E60] * (3 if high else 2)
        prefix += [HP_GATE if high else LP_GATE]
        if not high or (stage == 7 and xp == 20000):
            prefix += [0x80049D14, INSTALL, HP if high else LP]
        if not high:
            prefix += [BLAST]
        require(log[:len(prefix)] == prefix, ("recognition", log[:len(prefix)]))
        require(final_xp == (3350 if stage == 5 else xp), "cap")
        if walk == 35:
            expected = [(61, 0x700, 56, 77, -400, 61)]
            require(log.count(FLIGHT) == log.count(IMPACT) == 1, "launched hit")
        elif walk == 70:
            expected = [(87, 1, 54, 74, -93, 61)]
            require(FLIGHT not in log and log.count(IMPACT) == 1, "preflight hit")
        elif stage == 7 and xp == 20000:
            expected = [(45, 1, 57, 68, -302, -244), (46, 1, 55, 67, -275, -244),
                        (47, 1, 53, 66, -248, -244)]
        else:
            expected = []
            require(HP not in log and INSTALL not in log, "rejected command")
        require(requests == expected and not pending and not live, ("requests", requests))
        n = len(expected)
        require(log.count(EMITTER) == n and log.count(PARTICLE) == n * (5 if high else 8)
                and log.count(EXIT) == n + log.count(PARTICLE), "effect releases")
        print(f"stage={stage} walk={walk} {'HP' if high else 'LP'} xp={xp}->{final_xp} "
              f"requests={requests} peak={peak} particles={log.count(PARTICLE)}")
        if draft:
            require(run(rom, stage, walk, high, xp, draft) == result, "collision comparison")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    parser.add_argument("--compare", action="store_true")
    args = parser.parse_args()
    image = read_rom(args.rom)
    verify(image, comparison(image) if args.compare else None)
