"""Exercise the Fire startup bound and the four normal geometry trigger paths."""
from argparse import ArgumentParser
from collections import Counter
from struct import unpack_from

from unicorn import UC_ERR_READ_PROT, UC_HOOK_CODE, UC_PROT_EXEC, UcError
from unicorn.mips_const import UC_MIPS_REG_PC, UC_MIPS_REG_S0, UC_MIPS_REG_V0

from engine_contracts import (
    ARGS, CONTROLLER_COUNT, CURRENT, FREE_CONTROLLER, PARENT, POOL, SENTINEL,
    STACK, STRIDE, Probe, phys,
)
from layout import read_rom, require
from traces.audio.trace_geometry_sound import payload

CLONE, DISPATCH, WAIT, EXIT = 0x8002830C, 0x80028610, 0x80028794, 0x80028564
SCENE, MESH, TEX = 0x80310000, 0x80320000, 0x80340000
PLATFORMS, AWARDS = 0x802EDCE0, 0x802EE210
GEOMETRY, HEIGHT, MOTION, CAMERA = 0x8003A694, 0x8003A990, 0x8003ABF8, 0x802F0F58
JET_EVENT, JETS, WALLS = 0x802EE6CC, 0x802EFB68, 0x802EEF98
TRIGGERS, TRIGGER_COUNT = 0x801114F4, 0x802E8228
FLAGS = (0x802F18FC, 0x802F1920, 0x802F1904, 0x802F191C)


def tables(p, rom):
    """Install authenticated data in private memory, including the 3A parser outputs."""
    p.cpu.mem_write(0x2ECE30, payload(rom, "9D"))
    data = payload(rom, "3A")
    p.cpu.mem_write(phys(SCENE), data)
    magic, walls = unpack_from(">II", data)
    base = 8 + walls * 60
    floors = unpack_from(">I", data, base)[0]
    offset = base + 4 + floors * 184
    moving = unpack_from(">I", data, offset)[0]
    require((magic, walls, floors, moving) == (0x112233, 56, 36, 3), "stock movement records")
    p.put(0x802E729C, SCENE + 8)
    p.put(0x800C2568, SCENE + base + 4)
    p.put(0x80291C04, moving)
    p.put(0x80111FF0, SCENE + offset + 4)
    offset += 4 + moving * 184
    p.put(TRIGGER_COUNT, unpack_from(">I", data, offset)[0])
    p.put(TRIGGERS, SCENE + offset + 4)
    p.put(0x80111FF8, MESH)
    p.put(0x80291C10, 0x80200000)
    p.cpu.mem_write(0x200000, payload(rom, "87"))
    p.cpu.mem_write(0x370000, payload(rom, "3C"))
    p.cpu.mem_write(phys(TEX), payload(rom, "38"))
    p.run(0x80002DA8, args=(TEX,))


def jet_events(rom):
    """Find every stock writer of jet indices through Fire event subtype 3."""
    p = Probe(rom)
    tables(p, rom)
    base, count = p.get(TRIGGERS), p.get(TRIGGER_COUNT)
    events = [i for i in range(count) if p.get(base + 60 * i + 0x18) & 0xCFF0 == 0x8030]
    require(events == [13, 14, 23, 27, 30, 32, 35, 39, 42], "Fire jet groups")
    return events


def check_spawn(p, selector):
    """Bounds at contact entry, before the first player dispatch."""
    actor = p.get(0x802E73DC)
    x, y = unpack_from(">ii", p.cpu.mem_read(phys(actor + 0x2C), 8))
    dy, = unpack_from(">h", p.cpu.mem_read(phys(p.get(actor + 0x7C) + 14), 2))
    require((x >> 8, y >> 8) == ((-642, -124), (-642, -124), (9474, -484),
                                 (20421, 852), (42474, -120))[selector], "Fire spawn")
    require((dy, p.get(actor + 0xD8)) == (-6, 108), "initial descriptor and offset")
    for i in range(7):
        wall = p.get(0x802F10D0 + 2 * i, 2)
        require(abs((x >> 8) - p.get(SCENE + 8 + wall * 60)) > 24 + 42, "wall X")
    if not p.get(0x802F18C4, 2):
        return
    require(p.get(0x802F18C2, 2) == 7, "all jet comparisons enabled")
    for i in range(3):
        jet = p.get(0x802F18C6 + 2 * i, 2)
        require(jet < p.get(TRIGGER_COUNT), "jet index")
        tx, ty = unpack_from(">ii", p.cpu.mem_read(phys(p.get(TRIGGERS) + 60 * jet), 8))
        if abs((x >> 8) - tx) <= 24 + 40:
            top = (y - (dy + p.get(actor + 0xD8)) * 512) >> 8
            require((selector, jet, top, ty) == (4, 36, -324, -612) and top > ty, "jet Y")


def startup(rom, prior, selector, first, hot, slots, *, event=None, optional=True):
    """Use stock context switches, waits, exits, dispatch and controller allocation."""
    p = Probe(rom)
    p.run(0x80028280)
    # Leave out the disputed node at index 64. Also test a shorter list.
    p.put(POOL + (slots - 1) * STRIDE, 0)
    # Model unreachable nodes still charged to the global counter.
    stranded = 65 - slots if event is not None else 0
    p.put(CONTROLLER_COUNT, stranded, 2)
    for _ in range(prior):
        p.run(CLONE, args=(2, EXIT))
    p.run(CLONE, args=(0x15, 0x80016080))
    p.put(0x8009A910, 5)
    p.put(0x802E72C8, int(selector != 0))
    p.put(0x802C18F8, selector, 2)
    p.put(0x80291C0C, 1, 1)  # skip the separate menu and its own clear
    p.put(0x8009AFF6, int(optional), 2)
    tables(p, rom)
    if event is not None:
        # A reused bank can retain jet indices until the scanner's second pass.
        # Preload through the actual event writer and enable even unused slots.
        p.run(JET_EVENT, args=(p.get(TRIGGERS) + 60 * event,))
        p.put(0x802F18C2, 7, 2)
        require(p.get(0x802F18C4, 2), "event set jet count")
    # Model interrupts, display, file I/O, arena, sound,
    # random choices, scene advances, transform and render dependencies.
    # No boot or real-time loading interval is modeled.
    stubs = dict.fromkeys((
        0x800008D4, 0x800008DC, 0x80017F78, 0x8001C4E8, 0x8001C6D0,
        0x80070BA8, 0x80070D88, 0x800710F0, 0x80071088, 0x8001B928,
        0x8001C8D0, 0x800663E0, 0x80066390, 0x80065D64, 0x8008EA30,
        0x8008E980, 0x8001C98C, 0x80065CE0, 0x80002DC8, 0x80066478,
        0x80066410, 0x8007FCBC, 0x8007FA70, 0x800649F8, 0x80002588,
        0x8000322C, 0x8001BF70, 0x80064E90, 0x80064EC8,
        0x80080D40, 0x8003823C, 0x800382DC, 0x80064C18,
    ), 0)
    stubs.update({0x8001C2B4: 5, 0x8001C528: 0x140,
                  0x80015F80: 2, 0x80015FD8: 2, 0x80016008: 0x8000})
    if hot:
        stubs.update({0x80031494: 0, 0x800314CC: 0})  # artificial vertical overlap
    resources = {0x38: TEX, 0x87: 0x80200000, 0x3C: 0x80370000}
    launches = []
    visits = []
    released = None

    def watch(cpu, pc, *_):
        nonlocal released
        if pc == 0x80065CE0:
            stubs[0x8006643C] = resources.get(p.reg(ARGS[0]), 0x80380000)
        if pc == 0x8000D940:  # charge a live panel even if it would finish early
            p.reg(ARGS[0], 120)
            p.reg(UC_MIPS_REG_PC, WAIT)
        if pc in (JETS, WALLS) and not hot:
            check_spawn(p, selector)
            require(bool(p.get(0x802F18C4, 2)) == bool(selector and event), "reload state")
            if pc == JETS:
                p.reg(UC_MIPS_REG_S0, 7)  # a first contact would force the burst
        if hot and pc == JETS:
            fighter = p.get(0x802E73DC)
            # Synthetic contact with all three jets and the first wall.
            # Force the eighth-hit burst even on the first comparison.
            p.reg(UC_MIPS_REG_S0, 7)
            p.put(fighter + 0x2C, 0)
            p.put(fighter + 0xD8, 0)
            p.put(TRIGGERS, MESH + 0x12000)
            p.put(0x802F18C2, 7, 2)
            p.put(0x802F18C4, 1, 2)
            p.fill(0x802F18C6, 6, 0)
            p.fill(SCENE + 8 + 60 * p.get(0x802F10D0, 2), 8, 0)
        if pc == EXIT and visits == [0x800108FC, 0x802ECE30] and not released:
            released = (p.get(CURRENT), len(launches))
        if pc == CLONE:
            node = p.get(FREE_CONTROLLER)
            require(node or event is not None, "unexpected empty pool")
            launches.append((p.reg(ARGS[1]), node))
        if pc in (0x800108FC, 0x802ECE30, AWARDS, PLATFORMS):
            visits.append(pc)

    p.cpu.hook_add(UC_HOOK_CODE, watch)
    p.run(DISPATCH, stubs=stubs, count=50000)
    require(p.get(CONTROLLER_COUNT, 2) == 2 + optional + stranded, "loader, optional process and panel")
    # Each case fills all sixteen input slots. The first four cases cover
    # every table index. Index 43 is the Start handler at 80015088.
    # The short-pool case drains a full queue on every tick of the loader
    # wait. Rotate the partitions, then submit only Start on the last pass.
    passes = 64 if first == 43 else 1
    for turn in range(passes):
        p.put(0x800C11D4, 0x800C1330)
        base = first if passes == 1 else (turn % 4) * 16
        for i in range(16):
            key = 43 if turn == 63 else base + i
            p.put(0x800C1310 + 2 * i, key, 2)
        p.run(0x800130F8, end=DISPATCH)
        if turn + 1 < passes:
            p.run(DISPATCH, stubs=stubs, count=50000)
            require(p.get(CONTROLLER_COUNT, 2) == 2 + optional + stranded, "input processes retained")
    p.put(0x802ECD44, 64 - passes, 2)
    # With only 18 and the optional process, even the platform launcher
    # is suppressed. Stop at its older sibling in that case.
    has_platforms = slots >= 18 + optional
    p.run(DISPATCH, end=0x802EDD74 if has_platforms else 0x802EDA64, stubs=stubs, count=300000)
    has_awards = slots >= 19 + optional
    expected_visits = [0x800108FC, 0x802ECE30] + [AWARDS] * has_awards + [PLATFORMS] * has_platforms
    require(visits == expected_visits, "dispatch order")
    if not hot:
        require(released, "loader exit")
        loader, index = released
        require(loader == next(node for entry, node in launches if entry == 0x800108FC),
                "released node belonged to loader")
        if has_platforms:
            require(launches[index] == (GEOMETRY, loader), "reuse loader")
        else:
            require(len(launches) == index and p.get(FREE_CONTROLLER) == loader, "loader free")
    enabled = [node for entry, node in launches if entry == 0x80017024]
    require(len(enabled) == 1 and bool(enabled[0]) == (slots >= 34 + optional),
            "delayed gameplay-enable launch")
    counts = Counter(entry for entry, _ in launches)
    require(counts[0x8001BC98] == 1 and counts[0x80036964] == 3, "file-dependent launches")
    require(counts[0x8005EDF4] == 2 * hot and counts[0x800604CC] == hot and
            counts[0x8006085C] == 8 * hot, "effect subtrees")
    geometry = [node for entry, node in launches if entry == GEOMETRY]
    expected = 37 + optional + 11 * hot
    if not has_platforms:
        require(not geometry and not any(node for entry, node in launches if entry == PLATFORMS),
                "no platform slot")
        require(p.get(CONTROLLER_COUNT, 2) == stranded + slots - 1, "one returned slot")
        return
    require(len(geometry) == 3 + has_awards, "geometry attempts")
    # Later launches can fail during setup. The exiting loader still frees
    # one slot, even if nothing else remains reachable on the free list.
    successes = max(1, min(4, slots - (expected - 4)))
    require(list(map(bool, geometry)) == [True] * successes + [False] * (len(geometry) - successes),
            "geometry success prefix")
    geometry = geometry[:successes]
    for node, floor in zip(geometry, [0xFFFF] * has_awards + [11, 24, 30]):
        require(p.get(p.get(node + 0x704), 2) == floor, "first floor")
    active = set()
    node = p.get(SENTINEL)
    while node:
        require(node not in active, "loop in active list")
        active.add(node)
        node = p.get(node)
    require(len(active) == min(slots, expected) and
            len(active) + stranded == p.get(CONTROLLER_COUNT, 2), "population")
    require(set(geometry) <= active, "geometry lifetimes")
    require(bool(p.get(FREE_CONTROLLER)) == (expected < slots), "free head")


def missing_target(rom, index, page):
    """Inject a switch for the first missing child, then attempt its floor-list load.

    The load is the first operation of the request. With the low page
    protected nothing else happens. With synthetic readable contents the
    camera uses whatever list address they supply.
    """
    p = Probe(rom)
    tables(p, rom)
    p.put(CURRENT, PARENT)
    p.put(PARENT + 0x6F4, 0x802F1738)
    p.put(FLAGS[index], 1)
    head = 0
    for i in reversed(range(index)):
        p.put(POOL + i * STRIDE, head)
        head = POOL + i * STRIDE
    p.put(FREE_CONTROLLER, head)
    load = (0x802EDE28, 0x802EDF4C, 0x802EE0CC)[index]
    require(p.get(load) == 0x8C470704, "lw a3, 0x704(v0)")
    seen, spare = [], POOL + 8 * STRIDE
    p.put(spare, 0)

    def visit(cpu, pc, *_):
        require(p.reg(UC_MIPS_REG_V0) == 0, "missing floor owner")
        require(p.get(STACK - 0x48 + 0x10 + index * 4) == 0, "missing target slot")
        seen.append(p.get(PARENT + 0x6F4))
        # The pool was exhausted when the children were requested. Return
        # a slot now so that a camera request after the load is visible.
        p.put(FREE_CONTROLLER, spare)

    p.cpu.hook_add(UC_HOOK_CODE, visit, begin=load, end=load)
    fake = 0x80318000
    p.put(fake, 5, 2)
    p.put(0x704, fake)
    if page == "-":
        p.cpu.mem_protect(0, 4096, UC_PROT_EXEC)
    try:
        p.run(PLATFORMS, end=(0x802EDE9C, 0x802EDFC0, 0x802EE154)[index], stubs={0x80064EC8: 0}, count=50000)
        require(page == "r", "protected load completed")
    except UcError as error:
        require(page == "-" and error.errno == UC_ERR_READ_PROT and
                p.reg(UC_MIPS_REG_PC) == load, ("unexpected fault", index, error))
    require(len(seen) == 1, "one attempted load")
    if page == "-":
        require(p.get(PARENT + 0x6F4) == seen[0] and p.get(FREE_CONTROLLER) == spare,
                "no effect after the attempted load")
        return
    child = spare
    floor = p.get(0x800C2568) + 5 * 184
    require(p.get(child + 8) == CAMERA and p.get(child + 0x6F4) == 30, "camera request")
    for offset, delta in ((0, 0x6000), (4, 0xA000)):
        expected = (p.get(floor + offset) << 8) - (delta if index == 2 else 0)
        require(p.get(child + 0x6F8 + offset) == expected & 0xFFFFFFFF, "synthetic floor")


def trigger(rom, index, spare):
    """Check startup slots and subsequent motion handoffs with and without spare slots."""
    p = Probe(rom)
    tables(p, rom)
    p.put(CURRENT, PARENT)
    single = index == 3
    p.put(PARENT + 0x6F4, 0x802F1768 if single else 0x802F1738)
    p.put(FLAGS[index], 1)
    size = 1 if single else 3
    p.put(FREE_CONTROLLER, POOL)
    for i in range(size + spare - 1):
        p.put(POOL + i * STRIDE, POOL + (i + 1) * STRIDE)
    p.put(POOL + (size + spare - 1) * STRIDE, 0)
    p.run(AWARDS if single else PLATFORMS, end=EXIT if single else WAIT,
          stubs={0x80064C18: 0, 0x80064EC8: 0})
    for i in range(size):
        require(p.get(STACK - 0x48 + 0x10 + i * 4) == POOL + i * STRIDE, "stack slot")
    require(p.get(FLAGS[index]) == 2, "busy even if motion clone fails")
    requested = (2, 2, 3, 1)[index]
    head = 0 if spare <= requested else POOL + (size + requested) * STRIDE
    require(p.get(FREE_CONTROLLER) == head, "launch count")
    if not spare:
        return
    child = POOL + size * STRIDE
    if not single:
        if index == 2:
            require(p.get(child + 8) == HEIGHT and p.get(child + 0x6F4) == POOL + STRIDE,
                    "restart second platform")
            child += STRIDE
            spare -= 1
            if not spare:
                return
        require(p.get(child + 8) == CAMERA and p.get(child + 0x6F4) == 30, "camera")
        floor = p.get(0x800C2568) + (11, 24, 30)[index] * 184
        for offset, delta in ((0, -0x6000), (4, -0xA000)):
            coordinate = (p.get(floor + offset) << 8) + (delta if index == 2 else 0)
            require(p.get(child + 0x6F8 + offset) == coordinate & 0xFFFFFFFF, "camera position")
        child += STRIDE
        if spare == 1:
            return
    require(p.get(child + 8) == (HEIGHT if index < 2 else MOTION), "motion")
    require(p.get(child + 0x700) == (5, 4, 1, 6)[index], "motion step")
    require(p.get(child + 0x6F4) == POOL + (index % 3) * STRIDE and
            p.get(child + 0x704) == FLAGS[index], "target and completion word")
    if single:
        # Both bounds are -640. The down loop overshoots by two, then
        # the up loop adds a full six before clearing the word.
        p.put(CURRENT, child)
        waits = []

        def step(cpu, pc, *_):
            waits.append((p.reg(ARGS[0]), p.get(POOL + 0x6F8)))

        p.cpu.hook_add(UC_HOOK_CODE, step, begin=WAIT, end=WAIT)
        p.run(MOTION, end=EXIT, stubs={WAIT: 0})
        expected = list(range(-6, -643, -6)) + [-636]
        require(waits == [(2, value & 0xFFFFFFFF) for value in expected], "award motion")
        require(not p.get(FLAGS[index]), "motion completion")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    stock = read_rom(parser.parse_args().rom)
    for case in ((0, 0, 0, True, 64), (31, 1, 16, False, 64), (63, 2, 32, True, 64),
                 (63, 3, 48, True, 64), (48, 4, 43, True, 49)):
        startup(stock, *case)
    groups = jet_events(stock)
    for selector in range(5):
        for event in groups:
            startup(stock, 0, selector, 0, False, 38, event=event)
    for optional in (False, True):
        for slots in range(18, 38 + optional):
            startup(stock, 0, 4, 0, False, slots, event=39, optional=optional)
    for switch in range(4):
        for remaining in range(4):
            trigger(stock, switch, remaining)
    for missing in range(3):
        for low_page in "r-":
            missing_target(stock, missing, low_page)
    print("Fire geometry passed 5 startup, 45 spawn/group, 41 capacity, 16 trigger and 6 missing-target cases")
