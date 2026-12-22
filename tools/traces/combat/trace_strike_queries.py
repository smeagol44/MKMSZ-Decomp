"""Run all three decision queries through the strike core in a bounded Fire pair.

Supplied positions, action and record selection. Sound services are intercepted.
A forced actor substitution isolates the emitter's coordinate source.
"""
from argparse import ArgumentParser
from collections import Counter

from unicorn import UC_HOOK_CODE

from engine_contracts import ARGS, CURRENT, FREE_CONTROLLER, RETURN
from layout import read_rom, require
from sigma_engine import strike_sites
from traces.combat.trace_ice_slots import SET_RENDER, STUBS
from traces.stages.trace_fire_freeze import (
    CLONE, CORE, DISPATCH, EMITTER, EXTRA, MASK, PARTICLE, comparison, pair, place,
)

RESTART, SELECT, BORROW, DECIDE = 0x8007CB84, 0x80008174, 0x8000889C, 0x8000B34C
SOUND, RESULT, PENDING = 0x80064C18, 0x80111EA6, 0x8010BCE8
RECORDS, BLOCK = 0x800AF340, 0x802ECD88


def words(p, base):
    return tuple(p.get(base + i) for i in (0, 4, 8))


def particles(p, player, hero, boss, rival, substitute):
    """Use the real scheduler and first five particle constructors."""
    for owner in (player, boss):
        p.put(owner + 0x6DA, 5000, 2)
    # Change the linked actor before the emitter samples it. Leave the
    # inherited actor alone. Change the latter's facing after one dispatch.
    if substitute:
        p.put(boss + 0x6E0, hero)
    x, y, z = words(p, (hero if substitute else rival) + 0x2C)
    snapshot = x, (y - 0x3C00) & MASK, z
    p.put(hero + 0x8C, 16, 2)
    starts, renders = [], []

    def observe(cpu, pc, *_):
        c = p.get(CURRENT)
        actor = p.get(c + 0x6E0)
        if pc == PARTICLE:
            starts.append((tick, actor, words(p, c + 0x6F4)))
        else:
            renders.append((tick, p.get(actor + 0x8C, 2)))

    for pc in (PARTICLE, SET_RENDER + 4):
        p.cpu.hook_add(UC_HOOK_CODE, observe, begin=pc, end=pc)
    for tick in range(13):
        if tick == 1:
            p.put(boss + 0x6E0, rival)
            p.put(hero + 0x8C, 0, 2)
            p.put(rival + 0x2C, 0x123400)
        p.put(EXTRA, 2, 2)
        p.run(DISPATCH, stubs=STUBS, count=300000)
    passes = range(0, 13, 3)
    require(starts == [(i, hero, snapshot) for i in passes], ("coordinate source", starts))
    require(renders == [(i, 0x40 if i else 0x50) for i in passes], ("live facing", renders))


def query(rom, code, entry, index, separation, action=0x1D, substitute=False):
    p, services, player, hero, boss, rival = pair(rom, code)
    place(p, rival, boss, separation)
    p.put(CURRENT, boss)
    p.put(player + 0x6AA, action, 2)
    p.put(player + 0x6C2, index, 2)
    p.put(BLOCK, 7, 2)
    p.put(PENDING, 7, 2)
    p.put(RESULT, 7, 2)
    owner = player if entry == BORROW else boss
    kind = p.get(p.get(owner + 0x6E0) + 0x78, 2)
    descriptor = p.get(p.get(RECORDS + 4 * kind) + 4 * index)
    require(kind == (4 if entry == BORROW else 12) and descriptor >> 28 == 8, "stock record")
    head, successor = p.get(FREE_CONTROLLER), p.get(player)

    def state():
        return [(p.get(c + 0x63C), p.get(c + 0x640), p.get(c + 0x654, 2),
                 p.get(c + 0x6C4, 2), p.get(c + 0x6E0)) for c in (player, boss)]

    before, events = state(), []

    def trace(cpu, pc, *_):
        events.append((pc, p.get(CURRENT), *(p.reg(r) for r in ARGS[:2])))

    for pc in (CORE, CLONE, SOUND):
        p.cpu.hook_add(UC_HOOK_CODE, trace, begin=pc, end=pc)
    special = entry == BORROW and action == 0x1E and separation == 5
    hit = separation == 5 and (entry == BORROW or index == 8) and not special
    expected = 0x8000 if hit else 0x4000
    end = RESTART if entry == DECIDE or (entry == SELECT and hit) else RETURN
    args = (index, 0x80007F0C) if entry == SELECT else ()
    result = p.run(entry, end, args=args, stubs=services, count=150000)[0]
    expected_calls = [(CORE, owner, descriptor, 1)]
    if special:
        expected_calls.extend([(CLONE, player, 0x28, EMITTER), (SOUND, player, 0x145, 0)])
    require(events == expected_calls, ("query effects", events, expected_calls))
    require(p.get(RESULT, 2) == expected and p.get(BLOCK, 2) == 0, "published result and reset")
    require(p.get(PENDING, 2) == (0x145 if special else 0xFFFF), "sound selection")
    require(state() == before and p.get(CURRENT) == boss, "health, links and restoration")
    if entry == BORROW:
        require(result == expected, "AI return")
    if special:
        require(p.get(player) == head and p.get(head) == successor and
                p.get(head + 0x6E0) == hero and words(p, head + 0x680) == (5, boss, 0xFFFFC400),
                "effect inserted under player with opponent as coordinate source")
        particles(p, player, hero, boss, rival, substitute)
    else:
        require(p.get(player) == successor and p.get(FREE_CONTROLLER) == head, "unexpected child")


def verify(rom, code):
    for x in (5, 900):
        for index in (0, 4, 8):
            query(rom, code, SELECT, index, x)
        query(rom, code, DECIDE, 8, x)
        query(rom, code, BORROW, 19, x)
        query(rom, code, BORROW, 19, x, 0x1E)
    query(rom, code, BORROW, 19, 5, 0x1E, True)
    print("PASS: three decision entries, 13 fixtures including two five-particle schedules")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    parser.add_argument("--compare", action="store_true")
    args = parser.parse_args()
    data = read_rom(args.rom)
    require(Counter(m for _, _, m in strike_sites(data)) == {0: 70, 1: 3}, "wrapper modes")
    require([(s, pc) for s, pc, _ in strike_sites(data, CORE)] ==
            [("global", 0x8002BA58), ("global", 0x8002BA84)], "core callers")
    verify(data, None)
    if args.compare:
        verify(data, comparison(data))
