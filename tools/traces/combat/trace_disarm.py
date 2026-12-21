"""Verify 80057478's five detached-part requests and distinguish child allocation failures."""
from argparse import ArgumentParser

from unicorn import UC_ERR_WRITE_PROT, UC_HOOK_CODE, UC_PROT_EXEC, UC_PROT_READ, UcError
from unicorn.mips_const import UC_MIPS_REG_PC

from engine_contracts import (ARGS, CONTROLLER_COUNT, FREE_ACTOR, OBJECT, PARENT, POOL,
                              RETURN, ROW, phys)
from layout import read_rom, require
from traces.combat.trace_combat_stores import CASES, check, world
from traces.actors.trace_effect_ownership import ACTIVE, BUSY, DISPATCH, FLOOR, REFS, TOP, fixture, handles
from traces.stages.trace_floor_search import caller_reads
from traces.combat.trace_partner_reload import CHILD, PARTNER
from traces.stages.trace_prison_intro import ACTOR_POOL, RESOURCE, payload

CHANGE, PRESENT = 0x80057478, 0x8005E1FC
PALETTE, SELECTOR, INSERT, STEP = 0x8001C528, 0x800281A0, 0x80024650, 0x800304C0
FIGHTER = 0x80340000
# Detached bank slot, package where identified, palette offset, floor bias, first store.
KINDS = {
    0x15: (0x80112008, "8F", 0x1B7DC, 0xAC00, 0x80057520),
    0x16: (0x802C0FA0, "90", 0x1C418, 0xBE00, 0x800575B8),
    0x17: (0x80111ED0, "91", 0x1306C, 0xC800, 0x80057650),
    0x18: (0x802E823C, None, 0x19134, 0xB900, 0x800576E8),
    0x0F: (0x802E83E4, "23", 0x1C6AC, 0xAC00, 0x80057814),
}


def prepare(p, parent, actor, kind):
    p.put(actor + 0x78, kind, 2)
    p.put(actor + 0x8C, 0x140, 2)
    p.put(actor + 0x2C, 0x50000)
    p.put(actor + 0x30, 0x40000)
    p.put(parent + 0x6B4, 0x42000)
    p.put(parent + 0x6BC, 0xFFFF, 2)
    p.put(0x800C2568, ROW)
    p.put(0x80290998, 1)
    p.put(0x801AE580, 1, 1)
    p.put(ROW + 0xC, 2)
    p.put(ROW + 0x18, 0x2000, 2)
    p.put(ROW + 4, 0x480)
    p.put(0x802E7DC4 if kind == 15 else 0x80111528, FIGHTER)
    p.put(KINDS[kind][0], RESOURCE)


def launch(rom, kind, slots, protected):
    p = world(rom, slots)
    p.reg(ARGS[0], OBJECT)
    if kind not in KINDS:
        p.put(OBJECT + 0x78, kind, 2)
        check(p, CHANGE, {}, [], [], False)
        require(p.get(OBJECT + 0x78, 2) == kind, "other kind")
        return
    prepare(p, PARENT, OBJECT, kind)
    p.put(FIGHTER, 0x1234)
    _, _, offset, bias, first = KINDS[kind]
    base = POOL if slots else 0
    if kind == 15:
        new = 14
        stores = [(first, base + 0x680, 0x48000 + bias), (0x8005781C, base + 0x688, offset),
                  (0x80057820, base + 0x68C, 1), (0x80057824, base + 0x690, 0),
                  (0x80057828, base + 0x684, RESOURCE)]
    else:
        new = 20
        stores = [(first, base + 0x684, RESOURCE), (0x800576F0, base + 0x688, offset),
                  (0x800576F4, base + 0x68C, 0), (0x800576F8, base + 0x690, 0),
                  (0x80057700, base + 0x680, 0x42000 + bias)]
    check(p, CHANGE, {}, [(0x207, PRESENT, base)], stores, protected)
    require((p.get(OBJECT + 0x78, 2), p.get(OBJECT + 0x98), p.get(OBJECT + 0x74))
            == (new, FIGHTER, FIGHTER + 0x1234), "kind and stream")
    require(p.get(PARENT) == base and p.get(CONTROLLER_COUNT, 2) == slots, "new link")
    for node in (PARENT, POOL) if slots else (PARENT,):
        require((p.get(node + 0x714), p.get(node + 0x718)) == (0x50000, 0x40000), "position")
    flags = 0xFFFF if protected else ((p.get(0x8009A644 + 4*new) | 1) & 0xFFFF)
    require(p.get(PARENT + 0x6BC, 2) == flags and
            p.get(OBJECT + 0x8C, 2) == (0x140 if protected else 0x40), "flags")


def present(rom, kind, mode):
    _, file_id, offset, bias, _ = KINDS[kind]
    p = fixture(rom)
    p.put(FLOOR, 0x80380000)
    p.cpu.mem_write(phys(RESOURCE), bytes(payload(rom, file_id)))
    p.cpu.mem_write(phys(FIGHTER), bytes(payload(rom, "22" if kind == 15 else "8E")))
    actor = p.run(SELECTOR, args=(RESOURCE, 0, RESOURCE, 1))[0]
    require(actor == ACTOR_POOL, "origin actor")
    p.put(0x802C1AC0, POOL)
    p.put(0x802E73DC, actor)
    prepare(p, POOL, actor, kind)
    p.run(CHANGE, args=(actor,))
    require(p.get(POOL) == CHILD and p.get(CHILD + 8) == PRESENT, "actual launch")
    if mode in ("empty", "protected"):
        # Synthetic shortage with one lower-layer actor already active.
        p.put(FREE_ACTOR, 0)
        p.put(ACTIVE, actor)
        p.put(actor + 0x5C, 0xFFFF, 2)
        if mode == "protected":
            p.cpu.mem_protect(0, 0x1000, UC_PROT_EXEC | UC_PROT_READ)
    else:
        p.cpu.mem_protect(0, 0x1000, UC_PROT_EXEC)
        if mode == "texture":
            p.put(FLOOR, p.get(TOP) - 0x200)
    events = []

    def observe(cpu, pc, *_):
        events.append((pc, p.reg(ARGS[0])))

    for pc in (PALETTE, SELECTOR, INSERT):
        p.cpu.hook_add(UC_HOOK_CODE, observe, begin=pc, end=pc)
    stubs = {0x80064C18: 0, 0x80065200: 31}
    expected = [(PALETTE, RESOURCE + offset + 4)]
    if mode != "texture":
        expected.append((SELECTOR, RESOURCE + (0x108 if kind == 15 else 0x104)))
    try:
        p.run(DISPATCH, STEP if mode == "empty" else RETURN, stubs=stubs, count=150000)
    except UcError as err:
        require(mode == "protected" and err.errno == UC_ERR_WRITE_PROT and
                p.reg(UC_MIPS_REG_PC) == 0x8005E2A0 and events == expected and
                p.get(ACTIVE) == actor and not p.get(CHILD + 0x6E0), "selector shortage")
        handles(p, True)
        return
    require(mode != "protected", "missing trap")
    if mode == "texture":
        require(events == expected and p.get(REFS, 2) == 1 and not p.get(BUSY, 2)
                and not p.get(POOL), "palette remains after texture failure")
        return
    expected.append((INSERT, 0 if mode == "empty" else PARTNER))
    require(events == expected, ("resource sequence", events))
    height = (0x48000 if kind == 15 else 0x42000) + bias
    require(p.get(CHILD + 0x6B4) == height, "inherited height")
    handles(p, True)
    if mode == "empty":
        require(not p.get(CHILD + 0x6E0) and not p.get(ACTIVE) and p.get(0) == actor
                and not p.reg(ARGS[0]), "zero insertion and following animation argument")
        return
    # Force each landing while leaving waits, animation and cleanup in ROM.
    for floor in (height, height + 0xC800):
        require(p.get(ACTIVE) == PARTNER and p.get(CHILD + 0x6B4) == floor, "flight")
        p.put(PARTNER + 0x30, floor)
        p.run(DISPATCH, stubs=stubs, count=150000)
    require(not p.get(POOL) and not p.get(ACTIVE) and p.get(FREE_ACTOR) == PARTNER, "exit")
    handles(p, False)


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    image = read_rom(parser.parse_args().rom)
    caller_reads(image)
    for value in range(30):
        if value not in KINDS:
            launch(image, value, 0, False)
            continue
        for count, block in CASES:
            launch(image, value, count, block)
        if KINDS[value][1]:
            for condition in ("normal", "texture", "empty", "protected"):
                present(image, value, condition)
    print("Verified five disarm requests, 25 negative controls and 16 child cases")
