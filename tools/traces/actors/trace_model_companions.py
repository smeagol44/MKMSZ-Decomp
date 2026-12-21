"""Run original companion actors, paired quad requests and constrained launch schedules."""
from argparse import ArgumentParser

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_PROT_EXEC, UC_PROT_READ, UC_ERR_WRITE_PROT, UcError
from unicorn.mips_const import UC_MIPS_REG_A0, UC_MIPS_REG_PC

from engine_contracts import CURRENT, FREE_ACTOR, POOL, SENTINEL, STRIDE, phys
from layout import read_rom, require
from traces.actors.trace_effect_ownership import ACTIVE, BUSY, DISPATCH, REFS, fixture
from traces.actors.trace_model_grid import AIRBORNE, CHILD, EXTRA, GATE, SOURCE, STUBS, UPPERCUT, prepare
from traces.actors.trace_model_effects import ALLOC, DISCARD, EXIT, INSERT, REMOVE, WAIT
from traces.stages.trace_prison_intro import payload
from traces.render.trace_raw_model import unpack

PRIMARY, MIRROR, PAIR = SOURCE + 0x118, SOURCE + 0x230, CHILD + STRIDE
TICKS, BANK, FLOOR = 0x800A1600, 0x80210000, 0x80302000
XZ, XY = 0x80060E68, 0x80061220
# Direct callers of 80044964, RGB before the first step, radius, XY iterations.
PRESETS = (
    (0x80042B90, 0, 32, 64, 80, 13),
    (0x80044AF8, 32, 64, 0, 80, 13),
    (0x800472DC, 64, 0, 48, 90, 13),
    (0x8004AB0C, 128, 128, 192, 128, 6),
    (0x8004AB48, 128, 128, 192, 128, 13),
)


def floors(rom):
    p = fixture(rom)
    p.put(0x800C2568, FLOOR)
    p.put(0x80290998, 3)
    for i, y in enumerate((80, 60, 60)):
        row = FLOOR + 184*i
        p.put(0x801AE580 + i, 1, 1)
        p.put(row + 4, y)
        p.put(row + 12, 2)
        p.put(row + 16, 0xFFEC, 2)
        p.put(row + 24, 20, 2)
    cases = ((40, 0, 60, 1), (41, 0, 60, 1), (42, 0, 60, -1),
             (40, 1, 60, -1), (40, -1, 60, -1), (0, 0, 61, 0),
             (0, -20, 80, 0), (0, 20, 80, 0), (0, 0, 81, -1))
    for width, x, y, index in cases:
        actual = p.run(0x8004B71C, args=(width, x & 0xFFFFFFFF, y))[0]
        require(actual == (index & 0xFFFFFFFF), ("floor selection", width, x, y, actual))
    p.put(0x801AE581, 0, 1)
    require(p.run(0x8004B71C, args=(0, 0, 60))[0] == 2, "disabled tie winner")


def quads(rom, preset, enabled):
    entry, r, g, b, radius, iterations = preset
    p = fixture(rom)
    p.put(POOL + 8, entry)
    p.put(POOL + 0x6DA, 1, 2)
    p.put(POOL + 0x6F4, 10 << 8)
    p.put(POOL + 0x6F8, 40 << 8)
    p.put(POOL + 0x6FC, 100 << 8)
    p.put(0x802E73DC, 0x80301000)
    p.put(0x800C2568, FLOOR)
    p.put(0x80290998, 3)
    # Two floors below the origin, plus one excluded by Y.
    for i, y in enumerate((80, 60, 39)):
        row = FLOOR + 184*i
        p.put(0x801AE580 + i, int(enabled), 1)
        p.put(row + 4, y)
        p.put(row + 12, 2)
        p.put(row + 24, 10, 2)  # X equals the right endpoint.
    models, actors, samples = {}, {}, {XZ: [], XY: []}

    def visit(cpu, pc, *_):
        if pc not in (XZ, XY, WAIT, INSERT):
            return
        c = p.get(CURRENT)
        if pc in (XZ, XY):
            models[c] = pc
        if c not in models:
            return
        if pc == INSERT:
            actors[c] = p.reg(UC_MIPS_REG_A0)
        if pc == WAIT:
            plane = models[c]
            n = len(samples[plane]) + 1
            require(p.reg(UC_MIPS_REG_A0) == 2, "quad wait")
            descriptor = p.get(actors[c] + 0x98)
            count, faces, colors = unpack(p, descriptor, ">III")
            require(count == 2 and unpack(p, descriptor + 0x2C, ">iii") ==
                    (10, 60 if plane == XZ else 40, 100), "quad origin")
            size = radius - n*(8 if plane == XZ else 1)
            require(unpack(p, faces, ">hhh") ==
                    ((size, 0, -size) if plane == XZ else (size, -size, 0)), "plane and step")
            for i in range(8):
                require(unpack(p, colors + 4*i, ">BBB") == (r, g, b + n*(4 if plane == XZ else 2)),
                        "channel progression")
            samples[plane].append(passage)

    p.cpu.hook_add(UC_HOOK_CODE, visit)
    for passage in range(iterations + 2):
        p.put(EXTRA, 1, 2)
        p.run(DISPATCH, count=120000)
    require(samples == {XZ: list(range(6)) if enabled else [], XY: list(range(1, iterations + 1))}
            and not p.get(ACTIVE) and not p.get(SENTINEL), ("quad passes", samples))


def compare_copy(p, z):
    require(p.get(PRIMARY + 0x7C) == p.get(MIRROR + 0x7C) == PRIMARY + 0x108,
            "copied pointer remains in primary")
    dx, = unpack(p, PRIMARY + 0x114, ">h")
    require(p.get(MIRROR + 0x34) == z + 0x80, "Z snapshot")
    expected = bytearray(p.cpu.mem_read(phys(PRIMARY), 0x118))
    for off in (0x2C, 0x38):
        x = (p.get(PRIMARY + off) + dx * 512) & 0xFFFFFFFF
        expected[off:off+4] = x.to_bytes(4, "big")
    expected[0x8D] |= 0x10
    expected[0xFA:0xFC] = bytes(2)
    require(p.get(MIRROR) == PRIMARY and p.cpu.mem_read(phys(MIRROR + 4), 0x114) == expected[4:],
            "mirror payload and preserved link")


def ice_fixture(rom, bank):
    # Start at the child entry with the selector and delay from 8004AB84.
    # Leave the supplied source actor on the active list throughout.
    p = prepare(rom, 10, 0x80060A3C)
    p.cpu.mem_write(phys(BANK), bank)
    p.put(POOL + 0x6D8, 0x100, 2)
    p.put(POOL + 0x714, BANK)
    p.put(POOL + 0x718, 6)
    p.put(POOL + 0x6E4, 0xF88)
    p.put(POOL + 0x688, 0xF0)
    p.put(TICKS, 2)
    p.put(0x802C0FA4, 0x20000)
    return p


def ice_helper(rom, bank, interrupt):
    p = ice_fixture(rom, bank)
    frames, releases = [], []
    stream = BANK + p.get(BANK + 0xFA0)

    def visit(cpu, pc, *_):
        if pc == WAIT and passage < 6:
            require(p.get(POOL + 0x6E4) == stream + 4*(passage + 1), "Ice frame cursor")
            compare_copy(p, 0x20000)
            frames.append(passage)
        if pc == 0x8001C424:
            releases.append((passage, p.reg(UC_MIPS_REG_A0)))

    p.cpu.hook_add(UC_HOOK_CODE, visit)
    for passage in range(8):
        if passage == interrupt:
            p.run(DISCARD, args=(POOL,))
        p.put(EXTRA, 1, 2)
        p.run(DISPATCH, count=200000)
    require(frames == list(range(3 if interrupt == 3 else 6)), "Ice frame count")
    require(not p.get(SENTINEL) and p.get(REFS, 2) == 1, "Ice controller and palette")
    require(p.get(ACTIVE) == (MIRROR if interrupt == 3 else SOURCE), "Ice actor return")
    require(p.get(BUSY, 2) == int(interrupt is not None) and
            releases == ([] if interrupt else [(7, 0x200)]), "Ice texture return")


def chain(rom, bank, entry, free, ticks, protect=False):
    p = prepare(rom, 10, entry)
    p.cpu.mem_write(phys(BANK), bank)
    p.put(0x80291C10, BANK)
    p.put(0x80301000 + 0x6E0, 0x80302000)
    p.put(0x802C0FA4, 0x10000)
    p.put(SOURCE + 0x34, 0x20000)
    p.put(TICKS, ticks)
    p.put(SOURCE + 0x118*free if free else FREE_ACTOR, 0)
    stubs = STUBS.copy()
    del stubs[0x8001C2B4], stubs[0x8001C528]
    frames, removed, releases, started, xy = [], [], [], [], []
    interval = ticks // 2
    drop = 9 * interval
    z = 0x20000 if entry == UPPERCUT else 0x10000

    def visit(cpu, pc, *_):
        if pc == 0x80061220:
            xy.append(passage)
        if pc == 0x80060A3C:
            require(p.get(PAIR + 0x714) == BANK and p.get(PAIR + 0x718) == 7 and
                    p.get(PAIR + 0x6E4) == 0xF88, "mirror input")
        if pc == 0x80060D14:
            require(p.get(PAIR + 0x714) == MIRROR and p.get(PAIR + 0x6E0) == PRIMARY and
                    p.get(PAIR + 0x6E4) == BANK + p.get(BANK + 0xFA4), "handoff")
            started.append(passage)
        if pc not in (WAIT, REMOVE, 0x8001C424, EXIT) or p.get(CURRENT) != PAIR:
            return
        if pc == WAIT and not removed:
            require(p.reg(UC_MIPS_REG_A0) == ticks, "captured delay")
            compare_copy(p, z)
            frames.append(passage)
        if pc == REMOVE:
            removed.append((passage, p.reg(UC_MIPS_REG_A0)))
        if pc == 0x8001C424:
            releases.append((passage, p.reg(UC_MIPS_REG_A0)))

    def low_read(cpu, mode, addr, size, value, _):
        raise ValueError(("unexpected low read", hex(p.reg(UC_MIPS_REG_PC)), addr, size))

    p.cpu.hook_add(UC_HOOK_CODE, visit)
    p.cpu.hook_add(UC_HOOK_MEM_READ, low_read, begin=0, end=4095)
    if protect:
        p.cpu.mem_protect(0, 4096, UC_PROT_EXEC | UC_PROT_READ)
    for passage in range(11 if free == 2 else 61):
        p.put(EXTRA, 1, 2)
        try:
            p.run(DISPATCH, stubs=stubs, count=200000)
        except UcError as exc:
            expected = (0x80060B08, 0x80060C38, 0x80061BD0, 0x80061460)
            require(protect and exc.errno == UC_ERR_WRITE_PROT and
                    p.reg(UC_MIPS_REG_PC) == expected[free], ("first protected access", free))
            return
        if passage == 0:
            p.put(TICKS, 8)  # The running pair has already captured its delay.
            require(p.get(GATE) == (0 if free == 2 else POOL) and
                    p.get(SENTINEL) == (PAIR if free == 2 else POOL), "launcher lifetime")
        if passage == drop:
            require(p.get(BUSY, 2) == 1, "texture retained after actor return")
            # Reuse both slots before the final wait expires.
            require([p.run(ALLOC)[0], p.run(ALLOC)[0]] == [MIRROR, PRIMARY], "reuse order")
            p.put(PRIMARY + 0x9C, 0x201, 2)
    require(not protect and started == [0] and frames == list(range(0, drop, interval)),
            ("mirror cadence", frames))
    require(removed == [(drop, PRIMARY), (drop, MIRROR)] and releases == [(drop + 1, 0x200)],
            ("retained texture ID", removed, releases))
    require(xy == ([] if free == 2 else [1]) and not p.get(SENTINEL) and not p.get(ACTIVE)
            and not p.get(BUSY, 2) and p.get(REFS, 2) == 1, "final lists and resources")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    image = read_rom(parser.parse_args().rom)
    fighter = bytes(payload(image, "87"))
    floors(image)
    for row in PRESETS:
        for present in (False, True):
            quads(image, row, present)
    for interrupt in (None, 3, 7):
        ice_helper(image, fighter, interrupt)
    for capacity in range(4):
        chain(image, fighter, AIRBORNE, capacity, 2, protect=True)
    for capacity in (2, 3, 4):
        chain(image, fighter, AIRBORNE, capacity, 2)
    chain(image, fighter, UPPERCUT, 4, 4)
    print("10 floor queries, 10 paired quad runs and 11 file-87 mirror schedules passed")
