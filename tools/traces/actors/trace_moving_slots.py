"""Check the resident three-class poll and which launches could supply class 4."""
import argparse
from collections import defaultdict
from struct import unpack_from

import rabbitizer as rz
from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_A0, UC_MIPS_REG_S4

from census import transfer
from engine_contracts import CURRENT, FREE_ACTOR, FREE_CONTROLLER, Probe, SENTINEL
from layout import layout, read_rom, require
from traces.stages.trace_rope_contact import geometry
from workpkg import closing_jump_target, epilogue_word, tail_references

POLL, TAIL, END = 0x80063080, 0x80063360, 0x80063388
CLONE, DISPATCH, EARTH, CHILD = 0x8002830C, 0x80028610, 0x802F3F6C, 0x8002F264
TABLE, PLAYER, ACTIVE = 0x80320000, 0x802C1AC0, 0x80111C98


def class_values(code):
    """Follow static predecessors to the last a0 write at each direct call.

    Count only immediates or a move from zero. Report the rest for source
    review. Include the call delay, taken branch delays and normal fallthrough.
    A returned call clobbers a0. Does not infer computed control flow.
    """
    joins = defaultdict(set)
    for pc, word in code.items():
        edge = transfer(pc, word)
        if edge and edge[0] in ("jump", "branch"):
            joins[edge[1]].add(pc + 4)

    def sources(pc):
        yield from joins[pc]
        edge = transfer(pc - 8, code.get(pc - 8, 0))
        if not edge:
            yield pc - 4
        elif edge[3]:
            if edge[0] != "branch":
                yield None
            else:
                yield pc - 8 if edge[2] == "taken" else pc - 4

    for site, word in code.items():
        if word != 0x0C00A0C3:
            continue
        todo, seen, values = [site + 4], set(), set()
        while todo:
            pc = todo.pop()
            if pc in seen:
                continue
            seen.add(pc)
            if pc not in code:
                values.add(None)
                continue
            w = code[pc]
            ins = rz.Instruction(w)
            if w >> 16 in (0x2404, 0x3404):
                values.add(w & 0xFFFF)
            elif w == 0x2021:
                values.add(0)
            elif ((ins.modifiesRt() and (w >> 16 & 31) == 4) or
                  (ins.modifiesRd() and (w >> 11 & 31) == 4)):
                values.add(None)
            else:
                todo.extend(sources(pc))
        yield site, values


def audit(rom):
    regions = layout()[0]
    resident = next(r for r in regions if r.name == "global")

    def offset(addr):
        return resident.start + addr - resident.vma

    start, end = offset(POLL), offset(END)
    require(not tail_references(rom, "global", POLL, END, range(start, end)), "poll reference")
    require(not tail_references(rom, "global", TAIL - 4, END, range(offset(TAIL), end)), "tail reference")
    require(closing_jump_target(rom[start:offset(TAIL)], POLL) == 0x800630CC, "poll back edge")
    tail = unpack_from(">10I", rom, offset(TAIL))
    require(all(map(epilogue_word, tail)) and tail.count(0x03E00008) == 1 and
            tail[-2] == 0x03E00008, "detached epilogue")

    dynamic, stores = set(), set()
    calls = 0
    for r in regions:
        if r.role not in ("cpu", "asm"):
            continue
        code = {r.vma + i - r.start: unpack_from(">I", rom, i)[0] for i in range(r.start, r.end, 4)}
        for pc, values in class_values(code):
            calls += 1
            require(not {4, 0x73}.intersection(values), ("class immediate", r.name, hex(pc)))
            if None in values or not values:
                dynamic.add((r.name, pc))
        for pc, w in code.items():
            if w >> 26 in (0x29, 0x2B) and (w & 65535) in (0x6D8, 0x5F50):
                stores.add((r.name, pc))
    refs = tail_references(rom, "global", CLONE, CLONE + 4)
    require(len(refs) == calls == 732, "clone reference count")
    require(dynamic == {("global", pc) for pc in (
        0x8000B970, 0x8001318C, 0x800367E8, 0x80063288, 0x80063348,
        0x800634D8, 0x80065B7C, 0x80071AD4,
    )} | {
        ("overlay_water", 0x802ED3D4), ("overlay_bridge", 0x802ED2E0),
        ("overlay_wind", 0x802ED248), ("overlay_earth", 0x802F3FD0),
        ("overlay_fire", 0x802ED114),
    }, "dynamic clone sites")
    require(stores == {("global", pc) for pc in (
        0x80028360, 0x8002ED18, 0x8002ED34, 0x8002EE80, 0x8002EE9C,
        0x80035D68, 0x80044568, 0x8005C000, 0x80071B68,
    )} | {
        ("overlay_water", 0x802ED77C), ("overlay_fortress", 0x802ED76C),
        ("overlay_wind", 0x802ED5B8), ("overlay_earth", 0x802EFC00),
        ("overlay_fire", 0x802ED424),
    }, "review class and slot limit stores")
    require(unpack_from(">H", rom, offset(0x800A5F50))[0] == 2, "initial slot limit")
    for i in range(64):
        kind, entry = unpack_from(">HxxI", rom, offset(0x8009A9D4) + 8*i)
        require(not entry or kind in (0x300, 0x301), "input action class")
    require([len(group) for group in geometry(rom)] == [2, 3, 1, 8, 4], "rope table counts")


def exercise(rom, slots, *, earth=False, extra=0, flags=0, tag=0, exhausted=False, seed=0):
    """Use synthetic sleepers for the supplied positions. A third sleeper
    intentionally violates the ordinary class-4 launch contract.
    """
    p = Probe(rom, "overlay_earth")
    p.run(0x80028280)
    p.put(0x802ECE2C, 0, 2)
    p.put(0x802ECD44, 0, 2)
    p.put(0x80111FF0, TABLE)
    p.put(TABLE + 0xB8, 123)
    p.put(TABLE + 0xB8 + 0x14, flags)
    p.put(ACTIVE, 0)
    p.put(FREE_ACTOR, 0)
    players, actors = {}, {}
    for kind, x in enumerate((0, *slots), 1):
        c = players[kind] = p.run(CLONE, args=(kind, 0))[0]
        p.put(c + 0x6DA, 30000, 2)
        actor = actors[kind] = TABLE + 0x400 * kind
        p.put(c + 0x6E0, actor)
        p.put(actor + 0x2C, x & 0xFFFFFFFF)
        p.put(actor, p.get(ACTIVE))
        p.put(ACTIVE, actor)
    p.put(PLAYER, players[1])
    if tag:
        p.put(players[tag] + 0x69C, 0x8000)
    poll = p.run(CLONE, args=(0x15, POLL))[0]
    p.put(poll + 0x714, 1)
    p.put(poll + 0x28, players.get(seed, 0))
    if earth:
        p.run(CLONE, args=(0x15, EARTH))
    if exhausted:
        p.put(FREE_CONTROLLER, 0)
    events = []

    def trace(cpu, pc, *_):
        current = p.get(CURRENT)
        if pc == CHILD:
            events.append(("exit", p.get(current + 0x6D8, 2), p.get(current + 0x6E0)))
        if pc == 0x800631FC:
            events.append(("selected", p.reg(UC_MIPS_REG_S4)))
        if pc == 0x80028794:
            events.append(("wait", p.reg(UC_MIPS_REG_A0)))

    p.cpu.hook_add(UC_HOOK_CODE, trace)
    p.run(DISPATCH)
    first = [("exit", 4, 0x23)] if earth else []
    require(events == first + [("wait", 30)], ("initial dispatch", events))
    # Keep synthetic actors asleep at the timing boundary.
    if extra:
        for c in players.values():
            p.put(c + 0x6DA, extra + 2, 2)
    p.put(0x802ECD44, extra or 29, 2)
    p.run(DISPATCH)
    require(p.get(SENTINEL) == poll and p.get(0x801AE450) == 1, "poll live")
    return p, poll, players, actors, events[len(first)+1:]


def check(rom):
    for earth, extra in ((False, 0), (True, 0), (False, 32768)):
        p, poll, players, _, events = exercise(rom, (0, 0), earth=earth, extra=extra)
        require(events == [("wait", 60), ("exit", 4, 0x23)], "third slot")
        require(p.get(poll) == players[3] and not p.get(FREE_ACTOR), "no third occupant")
        require(p.get(poll + 0x714) == 123 << 8 and p.get(poll + 0x6E4) == 0x8001, "arguments")
    p, poll, _, _, events = exercise(rom, (0, 0), extra=32769)
    require(events == [("wait", 60)] and p.get(p.get(poll) + 0x6DA, 2) == 32767, "wrapped wait")
    p, poll, _, _, events = exercise(rom, (0, 0), exhausted=True)
    require(events == [("wait", 60)] and not p.get(FREE_CONTROLLER), "empty free list")
    *_, events = exercise(rom, (), flags=0x2000)
    require(events == [("wait", 30)], "inhibit flag")
    *_, events = exercise(rom, (1,), flags=0x2000, tag=2)
    require(events == [("wait", 60), ("exit", 3, 0x22)], "tag exception")
    for positions, seed, expected in (
        ((3, -8, 7), 0, 3), ((-9, 9, 0), 0, 2), ((0, 0, 0), 3, 3),
        ((0, 0, 0x80000000), 2, 2),
    ):
        p, poll, players, actors, events = exercise(rom, positions, seed=seed)
        require(events == [("selected", players[expected]), ("wait", 60),
                           ("exit", expected, expected + 0x1F)], ("synthetic selection", events))
        require(p.get(FREE_ACTOR) == actors[expected] and
                p.get(FREE_CONTROLLER) == players[expected], "separate returns")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("rom")
    image = read_rom(parser.parse_args().rom)
    audit(image)
    check(image)
    print("732 direct clone calls, 13 dynamic classes, 11 bounded dispatch pairs checked")
