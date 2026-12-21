"""Bounded stock N64 grid launches, foreground sweeps and forced interruptions."""
from argparse import ArgumentParser
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ
from unicorn.mips_const import UC_MIPS_REG_A0, UC_MIPS_REG_PC, UC_MIPS_REG_V0

from engine_contracts import (
    CONTROLLER_COUNT, CURRENT, FREE_ACTOR, FREE_CONTROLLER, POOL, Probe,
    SENTINEL, STRIDE, phys,
)
from layout import read_rom, require
from traces.actors.trace_effect_ownership import ACTIVE, CLONE, DISPATCH, fixture
from traces.actors.trace_model_effects import ALLOC, BOUNDS, DISCARD, EXIT, GRID, INSERT, REMOVE, WAIT, check
from traces.render.trace_raw_model import COUNT, CURSOR, DRAW, IDENTITY, unpack

GATE, EXTRA = 0x800A1620, 0x802ECD44
UPPERCUT, AIRBORNE = 0x800507D0, 0x80052898
SOURCE, CHILD = 0x8010BD20, POOL + STRIDE
MODEL = SOURCE + 0x118
PACKAGE = 0x80303000
PARK = 0x80061F44  # Stock loop that just waits two ticks.
# Sound, camera shake and RNG. Fail the mirror sibling's texture and
# the XY sibling's palette. The kind-11 palette request gets handle 128.
STUBS = {pc: 0 for pc in (0x80064FA4, 0x80064B00, 0x80064B98, 0x80064C18,
                          0x800556A4, 0x80065200)}
STUBS.update({0x80015F28: 0x8FF, 0x8001C2B4: 0xFFFFFFFF, 0x8001C528: 128})


def sweeps(rom):
    # Start at the lookup JAL and stop at either the loop advance or
    # the first instruction of the follow-up candidate checks.
    for scope, start, skip in (("overlay_prison", 0x802EEFD8, 0x802EF230),
                               ("overlay_prison", 0x802F165C, 0x802F1800),
                               ("overlay_temple", 0x802EFFBC, 0x802F0288)):
        p = Probe(rom, scope)
        p.put(SENTINEL, POOL)
        p.put(CURRENT, SENTINEL)
        p.put(POOL + 0x6D8, 2, 2)
        reached = []

        def follow(cpu, pc, *_):
            if pc == skip or pc == start + 36:
                reached.append(pc)

        p.cpu.hook_add(UC_HOOK_CODE, follow)
        for gate in (0, 1, POOL, CHILD):
            reached.clear()
            p.put(GATE, gate)
            expected = skip if gate == POOL else start + 36
            p.run(start, expected, args=(2,), count=80)
            require(reached == [expected], ("sweep comparison", scope, start, gate))


def prepare(rom, kind, entry):
    p = fixture(rom)
    require(p.run(ALLOC)[0] == SOURCE, "first actor")
    p.put(POOL + 8, entry)
    p.put(POOL + 0x6DA, 1, 2)
    p.put(POOL + 0x6D8, 2, 2)
    p.put(POOL + 0x6E0, SOURCE)
    p.put(POOL + 0x6AA, 0x610, 2)
    p.put(POOL + 0x6B8, 1)
    p.put(POOL + 0x654, 99, 2)
    p.put(SOURCE + 4, POOL)
    p.put(SOURCE + 0x78, kind, 2)
    p.put(SOURCE + 0x7C, BOUNDS)
    p.put(SOURCE + 0x6E, 48, 2)
    p.put(SOURCE + 0x70, 96, 2)
    p.put(SOURCE + 0x8C, 16 if kind == 11 else 0, 2)
    p.put(SOURCE + 0x5C, 0xFFFF, 2)
    p.put(SOURCE + 0x2C, 0x10000)
    p.run(INSERT, args=(SOURCE, ACTIVE))
    p.put(GATE, 0)
    p.put(0x8009A910, 6)  # XP clamp 20,000
    p.put(0x8011200C, 0 if kind == 11 else 10000)
    p.put(0x801AE724, 2, 2)
    p.put(0x80291C10, PACKAGE)
    p.put(0x800A132A, 1, 1)
    p.put(0x802C1AC0, 0x80301000)
    p.put(0x802E73DC, 0x80302000)
    return p


def draw(rom, mirrored):
    # Use stock range reductions on a fixed random word. Velocities
    # (256, -11520, -256) advance the corners by (1, -45, -1).
    p = prepare(rom, 11 if mirrored else 10, AIRBORNE)
    p.put(SOURCE + 0x9C, 600, 2)
    p.put(SOURCE + 0x9E, 7, 2)
    p.put(SOURCE + 0x34, 0x20000)
    p.run(DISPATCH, stubs=STUBS, count=90000)
    descriptor = p.get(MODEL + 0x98)
    require(unpack(p, descriptor + 0x2C, ">iiiH") == (256, 0, 512, 0), "placement")
    p.put(CURSOR, DRAW)
    p.put(COUNT, 0)
    p.put(0x802C1A08, 0x43800000)
    p.put(0x802E83F0 + 600*16, 0, 2)
    p.cpu.mem_write(phys(0x8009A930), struct.pack(">9h", *IDENTITY))
    p.run(0x80019114, args=(MODEL,), count=260000)
    require((p.get(CURSOR), p.get(COUNT)) == (DRAW + 64*88, 64), "64 draw nodes")
    for i in range(64):
        row, col = divmod(i, 8)
        node = DRAW + i*88
        require(unpack(p, node + 72, ">4H") == (0, 600, 7, 0), "texture and palette")
        # The top edge shrinks towards corner 3 by one eighth on
        # iteration zero. Both bottom positions and UVs coincide.
        x = (85 - 12*col if mirrored else 2 + 12*col) + 256
        x1 = x + (10 if mirrored else 11)
        u, v = 6*col, 12*row
        y = -258 + 24*row
        lo = (x if mirrored else x1, y + 21, u + 6, v + 12)
        corners = ((x, y, u + 6 if mirrored else u, v),
                   (x1, y, u if mirrored else u + 6, v), lo, lo)
        for j, (px, py, s, t) in enumerate(corners):
            vertex = node + 8 + 16*j
            require(unpack(p, vertex, ">3h") == (px, py, 511) and
                    unpack(p, vertex + 8, ">HHI") == (s << 5, t << 5, 0x80808080),
                    ("grid vertex", mirrored, i, j))


def reject(rom, entry):
    # The parent's check is before the clone. A second, independent
    # check belongs to the grid entry, after a conditional owner write.
    for gate in (1, CHILD):
        p = prepare(rom, 10, entry)
        p.put(GATE, gate)
        p.run(entry, 0x80053028 if entry == UPPERCUT else 0x80031DDC, stubs=STUBS)
        require(not p.get(POOL) and p.get(POOL + 0x654, 2) == 99, "blocked launch")
        p.put(POOL + 0x714, POOL)
        require(p.run(CLONE, args=(0x15, GRID[0]))[0] == CHILD, "forced clone")
        p.put(CURRENT, CHILD)
        p.run(GRID[0], EXIT)
        require(p.get(GATE) == gate and not p.get(POOL + 0x654, 2) and
                not p.get(SOURCE + 0x64), "busy child exit")


def unavailable(rom, entry):
    p = prepare(rom, 10, entry)
    p.put(FREE_CONTROLLER, 0)
    for _ in range(2):
        p.run(DISPATCH, stubs=STUBS)
    require(p.get(POOL + 0x6DA, 2) == 10000 and p.get(POOL + 0x654, 2) == 99 and
            not p.get(0x801AE724, 2) and not p.get(GATE) and not p.get(POOL) and
            p.get(ACTIVE) == SOURCE and p.get(CONTROLLER_COUNT, 2) == 1,
            "empty controller list still parks owner")


def interrupt(p, how):
    p.put(CURRENT, SENTINEL)
    if how == "replace":
        p.run(0x8002E078, args=(PARK, POOL))
        require(p.get(POOL + 8) == PARK and p.get(POOL + 0x6E0) == SOURCE,
                "reaction replaces continuation without releasing slot")
        return
    if how == "cancel":
        p.run(DISCARD, args=(CHILD,))
        return
    if how == "freeze":
        ticks = p.get(POOL + 0x6DA, 2)
        p.put(0x802ECE2C, 3, 2)
        for _ in range(4):
            p.run(DISPATCH)
        require(p.get(POOL + 0x6DA, 2) == ticks and p.get(CHILD + 0x6DA, 2) == 2,
                "restricted passes preserve both deadlines")
        p.put(0x802ECE2C, 0, 2)
        return

    p.run(DISCARD, args=(POOL,))
    p.run(REMOVE, args=(SOURCE, ACTIVE))
    require(p.get(FREE_ACTOR) == SOURCE and p.get(FREE_CONTROLLER) == POOL,
            "both original slots freed")
    if how == "released":
        require(p.get(POOL + 0x6E0) == SOURCE and p.get(SOURCE + 0x78, 2) == 10,
                "payload still present on free lists")
        return
    # Reuse the controller, with the original actor slot or a different
    # slot. The grid's inherited actor word still holds the old address.
    require(p.run(CLONE, args=(2, PARK))[0] == POOL, "recycled controller")
    other = p.run(ALLOC)[0]
    require(other == SOURCE, "recycled actor")
    if how == "different":
        other = p.run(ALLOC)[0]
        require(other == MODEL + 0x118, "fresh actor")
    require(p.get(CHILD + 0x6E0) == SOURCE, "original actor retained in clone")
    p.put(POOL + 0x6E0, other)
    p.put(other + 4, POOL)
    p.put(other + 0x78, 11 if how == "same" else 10, 2)
    p.run(INSERT, args=(other, ACTIVE))


def launch(rom, kind, entry, extra, how=None):
    p = prepare(rom, kind, entry)
    stubs = STUBS.copy()
    waits, resume, removals, sampled, siblings = [], [], [], [], []
    descriptor = CHILD + 0x628 - 0xA8

    def observe(cpu, pc, *_):
        if pc == WAIT and p.get(CURRENT) == CHILD:
            require(p.reg(UC_MIPS_REG_A0) == 2 and p.get(GATE) == POOL and
                    p.get(MODEL + 0x98) == descriptor and p.get(MODEL + 0x8C, 2) == 0x80,
                    "published model during grid wait")
            waits.append(passage)
        if pc in (0x80060A3C, 0x80061220):
            siblings.append(pc)
        if pc == 0x8001C528:
            stubs[pc] = 128 if p.get(CURRENT) == POOL else 0xFFFFFFFF
        if pc == 0x80003B54:
            # End the kind-11 owner trace at decision entry. Give the
            # scheduler the stock wait loop in place of future AI.
            resume.append(passage)
            p.reg(UC_MIPS_REG_PC, PARK)
        if pc == 0x80061ED0:
            sampled.append(p.reg(UC_MIPS_REG_V0))
        if pc in (REMOVE, DISCARD) and p.get(CURRENT) == CHILD:
            removals.append(p.reg(UC_MIPS_REG_A0))

    def low(cpu, access, addr, size, value, _):
        raise ValueError(("unexpected low read", hex(p.reg(UC_MIPS_REG_PC)), addr, size))

    p.cpu.hook_add(UC_HOOK_CODE, observe)
    p.cpu.hook_add(UC_HOOK_MEM_READ, low, begin=0, end=4095)
    stride = 2 if extra == 0 else 1
    for passage in range(60 * stride + 1):
        if passage == 20 and how:
            interrupt(p, how)
        p.put(EXTRA, extra, 2)
        p.run(DISPATCH, stubs=stubs, count=90000)
        if passage == 0:
            require(p.get(POOL + 0x714) == PACKAGE and p.get(CHILD + 0x714) == POOL and
                    p.get(CHILD + 0x6E0) == SOURCE and p.get(ACTIVE) == MODEL and
                    p.get(MODEL) == SOURCE, "independent clone arguments")
        if passage == 1:
            require(p.get(POOL + 0x654, 2) == (99 if kind == 11 else 0) and
                    p.get(POOL + 0x6DA, 2) == (150 if kind == 11 else 10000) and
                    p.get(0x801AE724, 2) == (1 if kind == 11 else 0), "parent state")
            require(p.get(SOURCE + 0x2C) == (0x29000 if kind == 11 else 0x10000),
                    "conditional X adjustment")
        if passage < 60 * stride:
            require(p.get(GATE) == POOL, "owner address retained")
    require(siblings == [0x80060A3C, 0x80061220], "sibling order")
    if how == "cancel":
        require(len(waits) == 20 and not sampled and not removals and
                p.get(FREE_CONTROLLER) == CHILD and p.get(ACTIVE) == MODEL and
                p.get(GATE) == POOL, "cancellation skips cleanup")
        return
    require(waits == list(range(0, stride * 60, stride)), "60 dispatch waits")
    require(resume == ([51] if kind == 11 and extra == 2 and not how else []),
            ("decision passes", resume))
    current = MODEL + 0x118 if how == "different" else SOURCE
    keep = how == "same" or kind == 11 and how != "different"
    require(sampled == [current] and removals == ([MODEL] if keep else [MODEL, current, POOL]),
            ("grid cleanup arguments", sampled, removals))
    require(not p.get(GATE) and p.get(CONTROLLER_COUNT, 2) == int(keep) and
            p.get(SENTINEL) == (POOL if keep else 0) and p.get(ACTIVE) == (current if keep else 0),
            "post-cleanup lists")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    image = read_rom(parser.parse_args().rom)
    for actor_kind in (10, 11):
        for available in (True, False):
            for protect in range(3):
                check(image, GRID, available, protect, kind=actor_kind)
    for facing in (False, True):
        draw(image, facing)
    sweeps(image)
    for start in (UPPERCUT, AIRBORNE):
        reject(image, start)
        unavailable(image, start)
    for ticks in range(3):
        launch(image, 10, AIRBORNE, ticks)
        launch(image, 11, UPPERCUT, ticks)
    for case in ("freeze", "replace", "released", "same", "different", "cancel"):
        launch(image, 11 if case == "different" else 10, AIRBORNE, 2, case)
    print("Grid checked across 12 allocation tests, 128 draw nodes, 12 overlay comparisons, "
          "4 vetoes, 2 shortages, 6 timings and 6 interruptions")
