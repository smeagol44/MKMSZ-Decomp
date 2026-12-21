"""Measure Earth rope replacement order and actor headroom in a partial stage fixture."""
from argparse import ArgumentParser

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_PC, UC_MIPS_REG_RA, UC_MIPS_REG_V0

from engine_contracts import ARGS, CURRENT, FREE_ACTOR, Probe, RETURN, SENTINEL, STACK, phys
from layout import read_rom, require
from traces.stages.trace_prison_intro import payload
from traces.render.trace_resource_slots import CACHE, HANDLES, SIZES, TEXTURES
from traces.stages.trace_rope_contact import WORK
from traces.stages.trace_rope_replacement import ACTIVE, LIFT, ROPE

SETUP, DISPATCH, ALLOC = 0x802EFBE4, 0x80028610, 0x800245A4
STRIP, SLOT6, BOB = 0x80018CBC, 0x802EF3F0, 0x802EF344
PLAYER, CONTROL, PICKUPS = 0x80370000, 0x80371000, 0x80350000
AUDIO = {0x80064EC8: 0, 0x80064C18: 0, 0x80080A88: 0, 0x80081148: 0}


def scene(rom, selector, difficulty, raised):
    p = Probe(rom)
    for start in (0x80028280, 0x80024520, 0x80066360, 0x8001C4E8):
        p.run(start)

    def load(name, address):
        p.cpu.mem_write(phys(address), bytes(payload(rom, name)))
        return address

    def link(mesh, tables, objects, vertices, counts):
        p.put(STACK + 16, counts)
        # The stage palette package is absent. Skip the first-color edit only.
        for reg, value in zip(ARGS, (mesh, tables, objects, vertices)):
            p.reg(reg, value)
        p.reg(UC_MIPS_REG_RA, RETURN)

        def skip_clear(cpu, pc, *_):
            p.reg(UC_MIPS_REG_PC, p.reg(UC_MIPS_REG_RA))

        hook = p.cpu.hook_add(UC_HOOK_CODE, skip_clear, begin=0x800240F0, end=0x800240F0)
        try:
            p.cpu.emu_start(0x80002588, RETURN, count=5000000)
            require(p.reg(UC_MIPS_REG_PC) == RETURN, "scene linking")
        finally:
            p.cpu.hook_del(hook)

    load("9C", 0x802ECE30)
    p.put(0x8009A910, 3)
    p.put(0x802C18F8, selector, 2)
    p.put(0x802E7DC8, difficulty, 2)
    p.put(0x802F5520, raised, 1)
    p.run(0x80002DA8, args=(load("33", 0x803A0000),))
    p.put(0x80291C10, load("87", 0x80200000))
    p.put(0x802E82B8, load("30", PICKUPS))
    p.run(0x802EFFA8)  # all Earth pickups available
    # Idle display slots. No video interrupts run in this fixture.
    p.put(0x802E7DAC, 0xFFFFFFFF)
    p.put(0x802E7298, 0xFFFFFFFF)
    link(load("31", 0x80300000), load("35", 0x80340000),
         0x80111FF8, 0x800BF28C, 0x802C1B60)
    require(p.get(0x80291C04) == 2, "Earth rope table")
    if selector == 4:
        # The encounter uses the preloaded model and a separate actor.
        saved = p.get(0x8009A630)
        p.put(0x802E829C, load("50", 0x80258000))
        p.put(0x801114F0, load("51", 0x80288000))
        p.put(0x800C271C, load("53", 0x80390000))
        link(load("52", 0x80380000), 0, 0x8010BCA0, 0x802C1A00, 0x802E82A0)
        p.put(0x8009A630, saved)
        actor = p.run(ALLOC)[0]
        p.put(0x802C1900, actor)
        p.put(actor + 0x7C, p.get(0x8010BCA0))
        p.put(actor + 0x64, 0x60)
        p.put(actor + 0x8C, 0x80, 2)
        p.put(actor + 0x8E, 1, 2)

    # Synthetic upload space, view and player. Use stock selector placement
    # but no player execution, HUD, enemy commands or main display loop.
    p.put(0x800BF2FC, 0x80400000)
    p.put(0x801AE478, 0x80360000)
    p.put(0x802C16C0, 0xFFFFFFFF)
    p.fill(0x80291000, 0x800, 0xFF)
    p.put(0x802C1BB4, 160)
    p.put(0x8009A8E8, 160)
    p.put(0x802E73DC, PLAYER)
    p.put(0x802C1AC0, CONTROL)
    p.put(CONTROL + 0x638, 0x80372000)
    p.put(PLAYER + 0x7C, PLAYER + 0x108)
    p.put(CONTROL + 0x6E0, PLAYER)
    p.run(0x8003BF4C, args=(PLAYER,))
    p.put(0x802ECE2C, 0, 2)
    p.put(0x802ECD44, 0, 2)
    parent = p.run(0x8002830C, args=(0x15, SETUP))[0]
    p.put(CURRENT, parent)
    p.run(SETUP, count=1000000)
    p.put(CURRENT, SENTINEL)
    p.run(0x80028408, args=(parent,))
    return p


def chain(p, head):
    result = []
    actor = p.get(head)
    while actor:
        require(actor not in result and len(result) < 80, "actor list")
        result.append(actor)
        actor = p.get(actor)
    return result


def strips(p, expected):
    actors = [a for a in chain(p, ACTIVE) if p.get(a + 8, 2) == 2]
    require([p.get(a + 0x98) for a in actors] == expected, "rope actor order")
    selectors = {p.get(a + 0x9E, 2) for a in actors}
    require(len(selectors) == 1, "shared palette")
    cache = 0x800B7A50 + selectors.pop() * 8
    require(p.get(cache) == 0x800B18B0 and p.get(cache + 4, 2) == len(actors),
            "rope palette references")
    return actors


def slot6_release(p, owner, child, actor):
    """Exercise one full velocity period and the raised-flag cleanup order."""
    require(p.get(owner + 0x6E0) == actor and p.get(child + 0x6E0) == actor and
            p.get(actor + 0x98) == PICKUPS and p.get(PICKUPS + 6 * 4) == 0x1088,
            "shared slot 6 actor")
    texture = p.get(actor + 0x9C, 2)
    palette = p.get(actor + 0x9E, 2) + 0x80
    # Direct palette_new bypasses the reference cache. Test occupancy,
    # not just the subsequent call to palette_release.
    selector = palette - 0x80
    busy = TEXTURES + 16*texture + 14
    row, refs = HANDLES + 8*palette, CACHE + 8*selector
    require(p.get(busy, 2) == 1 and p.get(row, 2) == p.get(row + 2, 2) == selector
            and p.get(SIZES + 2*selector, 2) == 256 and p.get(refs, 8) == 0,
            "slot 6 direct palette and busy texture")
    # Synthetic isolation to hold the owner and other stage actors still.
    p.put(CURRENT, child)
    p.run(0x80028870)
    step = velocity = 0x1400
    for tick in range(1, 81):
        p.run(DISPATCH)
        if tick % 2 == 0:
            velocity += step
            if abs(velocity) == 0xC800:
                step = -step
        require((p.get(actor + 0x10), p.get(actor + 0x18)) ==
                (step & 0xFFFFFFFF, velocity & 0xFFFFFFFF), ("oscillation", tick))
    p.put(CURRENT, child)
    p.run(0x800288A8)
    p.put(CURRENT, 0)

    released = []

    def observe(cpu, pc, *_):
        if p.get(CURRENT) == owner:
            released.append((pc, p.reg(ARGS[0]), p.get(FREE_ACTOR)))

    for pc in (0x80024B00, 0x8001C424, 0x8001C64C, 0x80028408):
        p.cpu.hook_add(UC_HOOK_CODE, observe, begin=pc, end=pc)
    p.put(0x802F5520, 1, 1)  # force the result of the index 1 award
    previous = p.get(FREE_ACTOR)
    for tick in range(1, 131):
        p.run(DISPATCH, stubs=AUDIO, count=100000)
        if p.get(FREE_ACTOR) == actor:
            break
    require(tick == 130 and released == [
        (0x80024B00, actor, previous), (0x8001C424, texture, actor),
        (0x8001C64C, palette, actor), (0x80028408, child, actor),
    ], ("slot 6 teardown order", tick, released))
    require(actor not in chain(p, ACTIVE) and p.get(FREE_ACTOR) == actor, "actor returned")
    require(p.get(busy, 2) == 0 and p.get(refs, 8) == 0xFFFF0000
            and p.get(row + 2, 2) == selector and p.get(SIZES + 2*selector, 2) == 256,
            "slot 6 texture free, palette still active, cache refs -1")
    # Isolated follow-ups. Cache reset and handle release are separate.
    p.run(0x8001C4E8)
    require(p.get(refs, 8) == 0 and p.get(row + 2, 2) == selector, "cache-only reset")
    p.run(0x8001C898, args=(palette,))
    require(p.get(row + 2, 2) == 0xFFFF and not p.get(SIZES + 2*selector, 2),
            "direct free comparison")


def replace(rom, selector, difficulty, raised=0, spare=None):
    p = scene(rom, selector, difficulty, raised)
    rope = p.run(0x80028510, args=(0x180, 0xFFFF))[0]
    count = 23 if difficulty <= 0 else 20
    early = selector < 3
    extra = selector >= 5 and not raised
    events, requests = [], []

    def selector_args(cpu, pc, *_):
        if p.reg(UC_MIPS_REG_RA) == 0x802EF4CC:
            requests.append(tuple(p.reg(r) for r in ARGS))

    p.cpu.hook_add(UC_HOOK_CODE, selector_args, begin=0x800281A0, end=0x800281A0)

    def observe(cpu, pc, *_):
        current = p.get(CURRENT)
        events.append((pc, current, p.get(current + 0x6E0)))

    for pc in (ROPE, LIFT, SLOT6, BOB, ALLOC, 0x802F0C40, 0x802F12F4):
        p.cpu.hook_add(UC_HOOK_CODE, observe, begin=pc, end=pc)

    for _ in range(1 if early else 4):
        p.run(DISPATCH, stubs=AUDIO, count=1000000)
    initial = strips(p, [WORK + 0xB8, WORK])
    require(sum(pc == ALLOC for pc, _, _ in events) == count + 2 + (selector == 4),
            "pickups, ropes and selector 4 stage actor")
    require([word for pc, _, word in events if pc == ROPE] == [7, 7] and
            p.get(rope + 0x6E0) == 7, "inherited texture frame count")
    free = chain(p, FREE_ACTOR)
    if spare is not None:
        for actor in free[:len(free) - spare]:
            require(p.run(ALLOC)[0] == actor, "synthetic pressure")
        free = chain(p, FREE_ACTOR)
        require(len(free) == spare, "initial headroom")
    if early:
        # Force lift contact and a completed award to skip the motion loop.
        p.put(CONTROL + 0x6B0, 1, 2)
        p.put(0x802C0D54, 1)
    table = p.get(0x80111FF0)
    endpoint = p.get(table + 0x42, 2)
    events.clear()
    if extra and not free:
        p.run(DISPATCH, end=0x802EF4D8, stubs=AUDIO, count=1000000)
        require(p.reg(UC_MIPS_REG_V0) == 0 and p.get(p.get(CURRENT) + 0x6E0) == 0,
                "slot 6 store through null")
    elif len(free) == int(extra):
        # Enter the replacement after any earlier, valid list insertion.
        p.run(DISPATCH, end=0x800369B4, stubs=AUDIO, count=1000000)
        p.run(0x800369B4, end=0x800246A4)
        require(p.get(CURRENT) == rope and p.reg(ARGS[0]) == 0, "rope load through null")
    else:
        p.run(DISPATCH, stubs=AUDIO, count=1000000)
        final = strips(p, [WORK + 0xB8, WORK, WORK])
        require(final == initial + [free[int(extra)]], "replaced actor identity")
        require(p.get(rope + 0x6E0) == 7, "retained frame count")
        visits = []

        def draw(cpu, pc, *_):
            visits.append(p.reg(ARGS[0]))

        p.cpu.hook_add(UC_HOOK_CODE, draw, begin=STRIP, end=STRIP)
        p.put(0x802C18F0, 0x803B0000)
        p.run(0x80017F80, args=(0, ACTIVE), stubs={STRIP: 0, 0x8001EC20: 0}, count=1000000)
        require(visits == final, "strip draw dispatch")
    sites = [0x802F12F4 if early else 0x802F0C40, LIFT]
    if extra:
        sites += [SLOT6, ALLOC]
        if free:
            sites.append(BOB)
            require(events[4][2] == free[0], "slot 6 child receives actor")
    if free or not extra:
        sites += [ROPE, ALLOC]
        require(events[-2][1:] == (rope, 7), "controller reuse")
    require([pc for pc, _, _ in events] == sites, ("replacement order", events))
    require(p.get(table + 0x42, 2) == (endpoint - 0x1356) & 0xFFFF, "endpoint")
    require(chain(p, FREE_ACTOR) == free[1 + int(extra):], "remaining free actors")
    require(requests == [(PICKUPS + 24, 0, PICKUPS, 1)] * int(selector == 4 or extra),
            "Earth file 30 slot 6")
    if selector == 5 and extra and spare is None:
        slot6_release(p, events[2][1], events[4][1], free[0])


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    for selector in range(1, 9):
        replace(rom, selector, 2)
    for selector, difficulty, raised in ((1, 0, 0), (3, 1, 0), (5, 2, 0), (6, 3, 0), (6, 1, 1)):
        for spare in range(2 + (selector >= 5 and not raised)):
            replace(rom, selector, difficulty, raised, spare)
    print("Earth setup, sibling order, actor pressure, strip visits and slot 6 teardown passed.")
