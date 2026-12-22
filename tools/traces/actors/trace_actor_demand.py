"""Actor generations shared by file 87 commands and the delayed Earth gate.

This splices two bounded fixtures. The injected commands, player state,
parked processes and reservations are deliberately outside normal play.
"""
from argparse import ArgumentParser

from unicorn import UC_ERR_WRITE_PROT, UC_HOOK_CODE, UC_PROT_EXEC, UC_PROT_READ, UcError
from unicorn.mips_const import UC_MIPS_REG_PC

from engine_contracts import ARGS, CURRENT, FREE_ACTOR, SENTINEL
from layout import read_rom, require
from traces.actors.trace_script_contracts import ACTOR, ADVANCE, END, FRAME, REPLACE, STREAM, WAIT
from traces.render.trace_resource_slots import CACHE, HANDLES
from traces.stages.trace_earth_rope import (
    ACTIVE, ALLOC, AUDIO, CONTROL, DISPATCH, PICKUPS, PLAYER, SLOT6, chain, scene,
)

BANK, GATE, CLONE = 0x80200000, 0x802EECF8, 0x8002830C
INSERT, REMOVE, BOSS = 0x80024650, 0x80024B00, 0x8006A9C8
GATE_STUBS = {**AUDIO, 0x800650EC: 64}


def prepare(rom, spare):
    p = scene(rom, 3, 2, 0)
    for _ in range(5):
        p.run(DISPATCH, stubs=AUDIO, count=1000000)
    active, free = chain(p, ACTIVE), chain(p, FREE_ACTOR)
    require((len(active), len(free), len(set(active + free))) == (23, 57, 80), "initial pool")
    for c in chain(p, SENTINEL):
        p.put(c + 0x6DA, 10000, 2)
    # Supply the gate entry directly, omitting the trigger and its siblings.
    p.put(PLAYER + 0x2C, 0x1B2778)
    p.put(CONTROL + 0x6AA, 0x303, 2)
    p.put(0x802F5E38, 0, 2)
    p.put(CURRENT, SENTINEL)
    gate = p.run(CLONE, args=(0x15, GATE))[0]
    require(gate != 0, "gate clone")
    p.run(DISPATCH, stubs=GATE_STUBS)
    require(p.get(gate + 0x6DA, 2) == 4, "first gate wait")
    for a in free[:len(free) - spare]:
        require(p.run(ALLOC)[0] == a, "reserve through allocator")
    p.put(CURRENT, CONTROL)
    p.put(PLAYER + 0x98, BANK)
    p.put(PLAYER + 0x64, 2)
    require(p.get(REPLACE) == 1 and p.get(CONTROL + 0x650) == 0, "initial companion state")
    return p, gate


def command(p, token, expected):
    pos = BANK + (0xDB8 if token == 11 else p.get(BANK + 41 * 4))
    require(p.get(pos) == token, "file 87 command")
    p.put(CONTROL + STREAM, pos)
    result = p.run(ADVANCE, args=(PLAYER,), count=200000)[0]
    require(result == (END if token == 11 else FRAME) and
            p.get(CONTROL + ACTOR) == PLAYER, "return and owner")
    if token == 11:
        require(p.get(CONTROL + 0x714) == p.get(CONTROL + 0x648) == expected, "helper")
    else:
        require(p.get(CONTROL + 0x650) == expected and p.get(REPLACE) == 0, "companion")
    require(p.get(expected + 0x7C) == expected + 0x108, "embedded bounds")


def empty_command(rom, token):
    p, _ = prepare(rom, 0)
    before = chain(p, ACTIVE)
    command(p, token, 0)
    require(chain(p, ACTIVE) == [] and chain(p, 0) == before and p.get(FREE_ACTOR) == 0,
            "writable page zero receives former head, no actors returned")


def delayed(rom, spare, mode):
    p, gate = prepare(rom, spare)
    waits, events = [], []

    def observe(cpu, pc, *_):
        c = p.get(CURRENT)
        if pc == WAIT:
            if c == gate:
                waits.append(p.reg(ARGS[0]))
        elif pc == ALLOC:
            events.append((pc, p.get(FREE_ACTOR)))
        elif pc == INSERT:
            require(p.reg(ARGS[1]) == ACTIVE, "actor list")
            events.append((pc, p.reg(ARGS[0])))
        else:
            events.append((pc, c))

    for pc in (ALLOC, INSERT, WAIT, SLOT6):
        p.cpu.hook_add(UC_HOOK_CODE, observe, begin=pc, end=pc)
    if mode == "palettes":
        for i in range(0x140, 0x240):
            p.put(HANDLES + i * 8 + 2, 1, 2)
    helper = p.get(FREE_ACTOR)
    command(p, 11, helper)
    if mode == "palettes":
        require(p.get(helper + 0x9E, 2) == 0xFF80 and p.get(CACHE) == 0x800B1A24
                and p.get(CACHE + 4, 2) == 1 and p.get(CACHE + 6, 2) == 0,
                "busy handles yield handle zero, insertion still occurs")
    else:
        require(p.get(helper + 0x9E, 2) == 0xC4, "normal palette")
    expected = [(ALLOC, helper), (INSERT, helper)]
    if mode == "recycle":
        p.run(REMOVE, args=(helper, ACTIVE))
        require(p.get(FREE_ACTOR) == helper and helper not in chain(p, ACTIVE), "released")
    else:
        companion = p.get(FREE_ACTOR)
        command(p, 16, companion)
        command(p, 16, companion)
        expected += [(ALLOC, companion), (INSERT, companion)]
    require(events == expected, "one pop and insertion per generation")
    before = chain(p, ACTIVE)
    slot = p.get(FREE_ACTOR)
    p.put(CURRENT, SENTINEL)
    for _ in range(297):
        p.run(DISPATCH, stubs=GATE_STUBS, count=200000)
    require(events == expected and waits[0] == 120 and len(waits) == 59
            and sum(waits) == 294, ("gate delay after initial four ticks", waits, events))
    if mode == "protected":
        p.cpu.mem_protect(0, 4096, UC_PROT_READ | UC_PROT_EXEC)
    # Success stops at the boss entry. A failed pop on writable memory
    # stops at the return PC of the original list insertion.
    try:
        p.run(DISPATCH, end=BOSS if slot else 0x802EF574, stubs=GATE_STUBS, count=200000)
        require(mode != "protected", "expected protected store")
    except UcError as exc:
        require(mode == "protected" and exc.errno == UC_ERR_WRITE_PROT
                and p.reg(UC_MIPS_REG_PC) == 0x802EF4D8 and chain(p, ACTIVE) == before,
                ("protected slot 6", exc))
    require(len(events) >= len(expected) + 2 and events[len(expected)][0] == SLOT6, "slot entry")
    owner = events[len(expected)][1]
    expected += [(SLOT6, owner), (ALLOC, slot)]
    if mode != "protected":
        expected.append((INSERT, slot))
    require(events == expected and p.get(owner + ACTOR) == slot, "slot ownership")
    if slot:
        after = chain(p, ACTIVE)
        require(len(after) == len(before) + 1 and set(after) == set(before) | {slot}
                and p.get(slot + 0x98) == PICKUPS, "live pickup")
        if mode == "recycle":
            require(p.get(CONTROL + 0x648) == p.get(CONTROL + 0x714) == slot == helper,
                    "unchanged links now name the pickup")
    elif mode == "writable":
        require(chain(p, ACTIVE) == before[:4] and chain(p, 0) == before[4:]
                and len(before) == 25 and p.get(FREE_ACTOR) == 0, "detached suffix")


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    for token in (11, 16):
        empty_command(rom, token)
    for spare, mode in ((57, "control"), (3, "last"), (3, "palettes"),
                        (2, "protected"), (2, "writable"), (1, "recycle")):
        delayed(rom, spare, mode)
    print("Two empty file 87 commands and six delayed Earth actor cases passed.")


if __name__ == "__main__":
    main()
