"""Trace snapshot coordinates, actor reuse and the window follower in a Fire pair.

Forced actions, parked opponent, no complete stage simulation. The original
scheduler runs the actor and controller allocators, constructors and releases.
See docs/campaigns/omega/13/omega13-ice.md for interventions and scope.
"""
from argparse import ArgumentParser
from collections import defaultdict

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_S6, UC_MIPS_REG_V0

from engine_contracts import ARGS, CURRENT, FREE_ACTOR
from layout import read_rom, require
from traces.combat.trace_contact_commands import EXIT, INSTALL, SERVICES
from traces.stages.trace_fire_freeze import DISPATCH, EMITTER, EXTRA, MASK, PARTICLE, pair, place

MOVE, COPY, RELEASE, OSCILLATE, CONTACT = 0x80059750, 0x800598BC, 0x80059BEC, 0x80059C80, 0x80059D6C
ZERO_HP, ROUTE, DEFEAT = 0x80054038, 0x80056D50, 0x80040D08
WINDOW, SAMPLE, HANDOFF = 0x8003C070, 0x8003C0FC, 0x80040C84
OFFSET, SPAWN, FRAGMENT, SHAKE = 0x80040FEC, 0x80040BC8, 0x80040A4C, 0x800556A4
ALLOC, REMOVE, READ_RENDER, SET_RENDER = 0x800245A4, 0x80024B00, 0x80046FB4, 0x8004711C
# Add the kind-specific sound and tagged sequence calls to the shared stubs.
STUBS = {**SERVICES, 0x80064B00: 0, 0x80064B98: 0, 0x80081148: 0, 0x80080A88: 0}


def run(rom, mode, replace=False):
    p, _, player, _, boss, rival = pair(rom, None)
    ice = mode != "defeat"
    if ice:
        p.put(boss + 0x6DA, 5000, 2)
        p.run(INSTALL, args=(player, MOVE))
        place(p, rival, boss, 8 if mode == "early" else 1000)
    else:
        p.put(player + 0x6DA, 5000, 2)
        p.put(boss + 0x654, 0, 2)
        p.run(INSTALL, args=(boss, ZERO_HP))

    ticks = defaultdict(list)
    owner, source = (None, None) if ice else (boss, rival)
    snapshot = None
    particle = None
    removed = exited = False
    origins, renders, directions, offsets = [], [], [], []

    def words(base, first):
        return tuple(p.get(base + first + i) for i in (0, 4, 8))

    def observe(_, pc, *_args):
        nonlocal owner, source, particle, snapshot, removed, exited
        c = p.get(CURRENT)
        slot = p.get(c + 0x6E0)
        if pc == COPY:
            owner = c
            require(p.get(c + 0x6D8, 2) == 0x204, "clone class")
        elif pc == CONTACT:
            require(c == owner, "contact controller")
            source = slot
        elif pc == EMITTER:
            require(p.get(c + 0x684) == owner and p.get(owner + 0x6E0) == slot == source
                    and p.get(c + 0x680) == (8 if ice else 14)
                    and p.get(c + 0x688) == 0xFFFFF600 and not removed, "snapshot input")
            x, y, z = words(slot, 0x2C)
            snapshot = x, (y - 0xA00) & MASK, z
        elif pc == PARTICLE:
            particle = c
            require(slot == source and words(c, 0x6F4) == snapshot, "inherited actor and XYZ")
        elif pc == READ_RENDER:
            if c != particle:
                return
            require(p.reg(UC_MIPS_REG_V0) == source, "old actor address")
            origins.append((c, removed, p.get(FREE_ACTOR) == source, p.get(source + 0x8C, 2) & 16))
        elif pc == SET_RENDER:
            if c != particle:
                return
            x, y, z = snapshot
            require(words(slot, 0x2C) == (x, y, (z - 1) & MASK), "new actor XYZ")
            render = p.reg(UC_MIPS_REG_V0) & 0xFFFF
            require(render == (0x40 | origins[-1][3]), "inherited facing")
            renders.append((slot, render))
            particle = None
        elif pc == REMOVE:
            if removed or c != owner:
                return
            require(p.reg(ARGS[0]) == source, "owner actor removal")
            removed = True
        elif pc == EXIT:
            if exited or c != owner:
                return
            require(removed and p.get(FREE_ACTOR) == source, "slot returned before exit")
            exited = True
        elif pc == SAMPLE:
            require(p.reg(UC_MIPS_REG_S6) == source, "window slot")
            if not removed:
                return
        elif pc in (OFFSET, FRAGMENT):
            require(slot == source and not removed, "defeat effect actor")
            (offsets if pc == OFFSET else directions).append(p.get(c + 0x680))
        ticks[pc].append(tick)

    for pc in (MOVE, COPY, RELEASE, OSCILLATE, CONTACT, ZERO_HP, ROUTE, DEFEAT, WINDOW, SAMPLE,
               HANDOFF, OFFSET, SPAWN, FRAGMENT, SHAKE, EMITTER, PARTICLE, REMOVE, EXIT,
               READ_RENDER, SET_RENDER):
        p.cpu.hook_add(UC_HOOK_CODE, observe, begin=pc, end=pc)

    end = {"early": 36, "late": 78, "expiry": 91, "defeat": 187}[mode]
    for tick in range(end):
        if mode == "late" and tick == 53:
            place(p, rival, boss, 8)
        if replace and exited and tick == ticks[EXIT][0] + 1:
            saved = p.cpu.context_save()
            require(p.run(ALLOC)[0] == source, "reallocate the released actor")
            p.cpu.context_restore(saved)
            p.put(source + 0x8C, 0x10, 2)
            p.put(source + 0x2C, 0x445566)
        p.put(EXTRA, 2, 2)
        p.run(DISPATCH, stubs=STUBS, count=300000)

    require(ticks[REMOVE] == ticks[EXIT] and exited, "owner release and exit")
    if ice:
        last = {"early": 11, "late": 53, "expiry": 88}[mode]
        require(ticks[MOVE] == ticks[COPY] == [0] and ticks[CONTACT] == list(range(11, last + 1))
                and ticks[OSCILLATE] == ([] if last == 11 else [52]), "contact windows")
        require(ticks[RELEASE] == [last] and ticks[REMOVE] == [last + 2], "cleanup window")
        if mode == "expiry":
            require(not ticks[EMITTER] and not ticks[PARTICLE], "expiry")
            return
        require(ticks[EMITTER] == [last] and ticks[PARTICLE] == list(range(last, last + 24, 3))
                and len(renders) == 8, "eight snapshot children")
        require(origins[1] == (owner, True, not replace, 16 if replace else 0)
                and renders[0][1] == 0x40 and renders[1][1] == (0x50 if replace else 0x40)
                and (renders[1][0] == source) != replace, "second particle reuse")
    else:
        require(all(ticks[pc] == [0] for pc in (ZERO_HP, ROUTE, DEFEAT, WINDOW, HANDOFF)),
                "defeat route")
        require(ticks[OFFSET] == [65, 66, 67] and
                offsets == [MASK + 1 - x for x in (0x5000, 0x2800, 0x7800)], "offset children")
        require(ticks[SPAWN] == ticks[EMITTER] == [137] and ticks[SHAKE] == [137, 185]
                and ticks[FRAGMENT] == list(range(137, 157)) and directions == [MASK, 1] * 10
                and ticks[PARTICLE] == list(range(137, 179, 3)) and len(renders) == 14,
                "fragment and snapshot children")
        require(ticks[REMOVE] == [185] and ticks[SAMPLE] == [185, 186], "post-release samples")
        require(words(0x80111E08, 8)[:2] == ((0x20000,) * 2 if replace else (0, 0)),
                "clamped X pair")


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    for mode in ("early", "late", "expiry", "defeat"):
        run(rom, mode)
        if mode != "expiry":
            run(rom, mode, True)
        print(mode, "scheduler checks passed")


if __name__ == "__main__":
    main()
