"""Exercise the Prison startup allocation window and retained lift-sign owners."""
from argparse import ArgumentParser
from struct import iter_unpack, unpack_from

from unicorn import UC_HOOK_CODE

from engine_contracts import ARGS, CURRENT, FREE_ACTOR, PARENT, Probe, phys
from layout import layout, read_rom, require
from traces.audio.trace_geometry_sound import payload
from traces.stages.trace_prison_intro import startup as intro_startup
from workpkg import MAX_TAIL, closing_jump_target, epilogue_word, tail_references

MAIN, CLONE, DISPATCH, WAIT = 0x802EE320, 0x8002830C, 0x80028610, 0x80028794
RECORDS = [0x802F2460, 0x802F2510, 0x802F24B8, 0x802F2568, 0x802F25C0]
IMAGES, MESH, SCENE, BANK = 0x802F26C8, 0x80320000, 0x80360000, 0x80370000
ACTORS, STRIDE, FLOOR, TOP = 0x8010BD20, 0x118, 0x801AE478, 0x800BF2FC
STUBS = {0x8001D7F0: 0, 0x80000A48: 0}


def boundaries(rom):
    scope = "overlay_prison"
    region = next(r for r in layout()[0] if r.name == scope)
    delta = region.vma - region.start
    tail, end = 0x802EED24, 0x802EED58
    require(closing_jump_target(rom[MAIN-delta:tail-delta], MAIN) == 0x802EE63C, "back edge")
    words = [w for w, in iter_unpack(">I", rom[tail-delta:end-delta])]
    require(len(words) == 13 <= MAX_TAIL and all(map(epilogue_word, words)), "epilogue")
    require([i for i, w in enumerate(words) if w == 0x03E00008] == [11], "return")
    refs = tail_references(rom, scope, tail-4, end, set(range(tail-delta, end-delta, 4)))
    require(refs == ["global 80038724 (ROM 039324): address built from 80038720 is 802EED24"], refs)
    # Case zero of fire_script_dispatch names the Fire overlay, not these
    # restores. Check the callback in both scopes, including data words.
    callback = 0x800386C4
    require(not tail_references(rom, scope, callback, callback+4), "Prison callback")
    refs = tail_references(rom, "overlay_fire", callback, callback+4)
    require(refs == [f"file_9d_data {0x800E5540+i:08X} (ROM {0xE6140+i:06X}): word 800386C4"
                     for i in (0, 48, 96)], refs)
    for i in range(10):
        require(unpack_from(">I", rom, 0xCA030 + 48*i + 24)[0] != callback, "Prison pickup")


def cold(rom):
    p = Probe(rom)
    p.cpu.mem_write(phys(0x802ECE30), payload(rom, "9F"))
    p.cpu.mem_write(phys(MESH), payload(rom, "4A"))
    p.cpu.mem_write(phys(SCENE), payload(rom, "4E"))
    p.cpu.mem_write(phys(BANK), payload(rom, "49"))
    p.put(0x80111FF8, MESH + 24)
    p.put(0x802E729C, SCENE + 8)
    p.put(0x800C2568, SCENE + 12 + 60 * p.get(SCENE + 4))
    p.put(0x802E82B8, BANK)
    p.put(0x8009A910, 4)
    p.run(0x8001C98C, count=50000)
    p.put(0x802C16C0, 0xFFFFFFFF)

    def drain(cpu, pc, *_):
        p.put(0x802C16C0, 0xFFFFFFFF)

    p.cpu.hook_add(UC_HOOK_CODE, drain, begin=0x8001D7F0, end=0x8001D7F0)
    for file in ("4D", "5D"):
        p.cpu.mem_write(0x200000, payload(rom, file))
        p.run(0x80002DC8, args=(0x80200000,), stubs=STUBS, count=300000)
    require(p.get(FLOOR) == 0x803BA528, "Prison package allocation")
    return p


def stage_data(p, rom):
    require(intro_startup(rom) == 25, "intro inputs and initial streams")
    for row in RECORDS:
        require(p.get(row + 0x52, 2) == 0 and p.get(row + 0x54) == 5, "initial stop and step")
        y, = unpack_from(">i", p.cpu.mem_read(phys(row + 0x44), 4))
        floor = p.get(0x800C2568) + 184 * p.get(row + 8)
        require(p.get(floor + 4) == y & 0xFFFFFFFF, "starting surface")
        for i in range(3):
            selector = p.get(row + 20 + 16 * i)
            if selector == 0xFFFFFFFF:
                require(i == 2, "absent final sign")
                continue
            require(4 <= selector <= 7 and p.get(row + 32 + 16 * i) <= 3, "selector and bit")
            if i:
                target, = unpack_from(">i", p.cpu.mem_read(phys(row + 0x44 + 4 * i), 4))
                require(target < y, "ordered stops")
                y = target
    scene = payload(rom, "4E")
    offset = 4
    for stride in (60, 184, 184):
        offset += 4 + unpack_from(">I", scene, offset)[0] * stride
    center = p.get(MESH + 24 + 72 * 103 + 44) + 500
    require(center == 14068, "panel wake center")
    passage = {1: 10, 2: 17, 3: 18, 5: 20}
    for selector in range(1, 10):
        p.put(0x802C18F8, selector, 2)
        p.run(0x8003BF4C, args=(PARENT,))
        x, y = (v >> 8 for v in unpack_from(">ii", p.cpu.mem_read(phys(PARENT + 44), 8)))
        require(abs(x - center) > 1500, "panel wake interval")
        if selector in passage:
            require(x < p.get(SCENE + 8 + passage[selector] * 60) - 203, "passage threshold")
        for i in range(24):
            tx, ty, _, w, h, active, flags = unpack_from(">7i", scene, offset + 4 + 60 * i)
            if (active or i == 5) and ty - h <= y <= ty and tx - w // 2 <= x <= tx + w // 2:
                require((i, flags) == (21, 0x800), "spawn trigger")


def slots(p, pressure):
    p.run(0x8001C4E8)
    p.run(0x8001C8D0, count=300000)
    require(p.get(TOP) == 0x80400000, "released stack")
    if isinstance(pressure, int):
        # Model a retained arena with exactly this many 32x26 images
        # available after the 32x64 player request.
        p.put(FLOOR, p.get(TOP) - 32 * (64 + 26 * pressure))
    ids = [p.run(0x8001C2B4, args=shape)[0] for shape in [(32, 64)] + [(27, 26)] * 4]
    successes = pressure if isinstance(pressure, int) else 4
    first = 0x200 if pressure is None else 0x203
    require(ids == list(range(first, first + 1 + successes)) + [0xFFFFFFFF] * (4 - successes),
            "fixed reuse then stack fallback")
    for i, slot in enumerate(ids[1:]):
        p.put(IMAGES + 8 + i * 2, slot & 0xFFFF, 2)


def launch(p, count, occupied):
    """Start every successful prefix with stock dispatch and no unrelated processes."""
    p.run(0x80028280)
    p.run(0x80024520)
    for _ in range(occupied):
        p.run(0x800245A4)
    for row in RECORDS[:count]:
        child = p.run(CLONE, args=(0x56, MAIN))[0]
        p.put(child + 0x6F4, row)
    allocations, copies, ready = [], [], []

    def observe(cpu, pc, *_):
        if pc == WAIT and p.reg(ARGS[0]) == 120:
            ready.append(tick)
        if pc == 0x800245A4:
            allocations.append(tick)
        if pc == 0x802EE5DC:
            source = p.reg(ARGS[2])
            actor = p.get(p.get(CURRENT) + 0x6F8)
            require(0 <= actor - ACTORS < 80 * STRIDE and (actor - ACTORS) % STRIDE == 0, "source record")
            require(actor + 0x60 <= source <= actor + 0x90, "source offset")
            copies.append(tick)

    initial = [p.get(IMAGES + i * 4) for i in range(4, 8)]
    hook = p.cpu.hook_add(UC_HOOK_CODE, observe)
    try:
        for tick in range(7):
            p.run(DISPATCH, stubs=STUBS, count=100000)
            if not tick and count == 5 and not any(initial):
                require(all(p.get(IMAGES + i * 4) for i in range(4, 8)), "first pass publication")
    finally:
        p.cpu.hook_del(hook)
    require(len(copies) % 4 == 0 and max(copies, default=0) <= 6, "four chunks per copy")
    require(len(ready) == count and max(allocations) <= 4, "startup window")
    require(len(allocations) == 1 + count * 2, "present signs")
    require(p.get(FREE_ACTOR) == ACTORS + STRIDE * (occupied + len(allocations)), "actor count")
    return [p.get(IMAGES + i * 4) for i in range(4, 8)]


def movement(rom, index):
    """Drive one row at a time. Use real tagged parameter initialization and every floor step."""
    p = cold(rom)
    slots(p, None)
    launch(p, 5, 16)
    row = RECORDS[index]
    mesh = [MESH + 24 + 72 * p.get(row + i) + 44 for i in (0, 4)]
    wall = SCENE + 8 + 60 * p.get(row + 12)
    floor = p.get(0x800C2568) + 184 * p.get(row + 8)
    x = p.get(floor)
    require(all(abs(p.get(a) - x) <= 1 for a in mesh), "mesh alignment")
    y0 = p.get(floor + 4)
    offsets = [(p.get(a + 4) - y0) & 0xFFFFFFFF for a in mesh + [wall]]
    require(offsets == [[12, 12, 25], [14, 14, 25], [12, 12, 25],
                        [13, 13, 25], [1, 1, 25]][index], "independent surface offsets")
    player, buttons = PARENT + 0x1000, PARENT + 0x2000
    p.put(0x802E73DC, player)
    p.put(0x802C1AC0, PARENT)
    p.put(PARENT + 0x638, buttons)
    p.put(0x802C0D54, 7)
    updates, stops = [], []
    stubs = dict(STUBS)
    stubs.update({0x80064C18: 0, 0x80064DD0: 0, 0x80080A88: 0, 0x80015FD8: 0,
                  0x800650EC: 20, 0x80080D40: 0, 0x80081148: 0})

    def watch(cpu, pc, *_):
        if pc == 0x80080D40:
            data = p.reg(ARGS[1])
            require(p.get(data) == 11 and p.get(data + 5, 1) == 20, "tag update")
            updates.append(p.get(data + 4, 1))
            # Keep the modeled rider at the requested level on arrival.
            p.put(player + 48, (target << 8) & 0xFFFFFFFF)
        if pc == 0x80064DD0:
            require(p.reg(ARGS[2]) == 20 and p.reg(ARGS[3]) == updates[-1], "arrival parameters")
            stops.append(p.get(floor + 4))

    p.cpu.hook_add(UC_HOOK_CODE, watch)
    last = 2 if index == 0 else 1
    for destination in list(range(1, last + 1)) + [0]:
        target = p.get(row + 0x44 + 4 * destination)
        source = p.get(floor + 4)
        p.put(player + 44, (x << 8) if destination else 0)
        p.put(player + 48, ((source if destination else target) << 8) & 0xFFFFFFFF)
        p.put(buttons, 0x22 if destination else 0, 2)
        delta = (target - source + 0x80000000) % 0x100000000 - 0x80000000
        updates.clear()
        stops.clear()
        for _ in range(600):
            p.run(DISPATCH, stubs=stubs, count=100000)
            if stops:
                break
        require(stops == [target] and len(updates) == (abs(delta) + 4) // 5, "stop and step count")
        require([(p.get(a + 4) - target) & 0xFFFFFFFF for a in mesh + [wall]] == offsets,
                "mesh, surface and wall translated together")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    stock = read_rom(parser.parse_args().rom)
    boundaries(stock)
    for n in range(6):
        probe = cold(stock)
        if n == 0:
            stage_data(probe, stock)
        slots(probe, None)
        owners = launch(probe, n, 16) if n else []
        if n >= 3:
            require(all(owners), "all four signs published")
        # Allow every truncated prefix a larger free list on its next
        # entry. Charge all palette handles before this second startup.
        probe.put(FLOOR, 0x803BA528 + 448 * 512)
        slots(probe, "rejoin")
        owners = launch(probe, 5, 16)
        require(all(owners), "all four signs after rejoin")
    for remaining in (4, 3, 2, 1, 0):
        slots(probe, remaining)
        retained = launch(probe, 5, 20 + remaining)
        require(retained[remaining:] == owners[remaining:], "stale owners retained")
        owners = retained
    for n in range(5):
        movement(stock, n)
    print("Prison lifts passed: six prefixes and rejoins, five pressure states, eleven movements")
