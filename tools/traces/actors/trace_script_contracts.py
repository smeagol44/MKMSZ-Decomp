"""Bounded replay of the original N64 animation interpreter and its consumers.

Guest RAM uses synthetic owners throughout. Stock file 87 and hand-built
boundary cases stay in memory. No ROM bytes or frame records are exported.
"""
import argparse

from unicorn import UC_ERR_WRITE_PROT, UC_HOOK_CODE, UC_PROT_READ, UcError
from unicorn.mips_const import UC_MIPS_REG_PC, UC_MIPS_REG_S1, UC_MIPS_REG_V0

from engine_contracts import ARGS, CURRENT, FREE_ACTOR, OBJECT, PARENT, STACK, Probe, phys
from engine_contracts import POOL, RETURN, STRIDE
from traces.actors.trace_effect_ownership import CLONE, DISPATCH, fixture
from layout import read_rom, require
from traces.stages.trace_prison_intro import RESOURCE, payload, word

ADVANCE, BIND, WAIT = 0x800304C0, 0x8001BDA0, 0x80028794
PLAYER, LIST, REPLACE = 0x802C1AC0, 0x80111C98, 0x8009F744
OTHER, VICTIM, CHILD = 0x80302000, 0x80303000, 0x80304000
SCRIPT, TRACK = 0x80305000, 0x80306000
ACTOR, STREAM = 0x6E0, 0x6E4
FRAME, END, INLINE = 0x4001, 0x4002, 0x8001


def setup(rom, bank, words=()):
    p = Probe(rom)
    p.cpu.mem_write(phys(RESOURCE), bank)
    p.put(CURRENT, PARENT)
    p.put(PLAYER, PARENT)
    p.put(PARENT + 0x640, OTHER)
    p.put(PARENT + 0x63C, VICTIM)
    p.put(PARENT + 0x714, VICTIM)
    p.put(PARENT + STREAM, SCRIPT)
    p.put(OTHER + STREAM, SCRIPT + 0x80)
    p.put(0x802C194C, OTHER)
    for c, a in ((PARENT, OBJECT), (OTHER, VICTIM)):
        p.put(c + ACTOR, a)
        p.put(a + 0x98, RESOURCE)
        p.put(a + 0x64, 2)
        p.put(a + 0x7C, a + 0x108)
    for i, v in enumerate(words):
        p.put(SCRIPT + i * 4, v)
    p.put(LIST, 0)
    p.put(REPLACE, 0)
    return p


def observe(p):
    waits, frames = [], []

    def visit(cpu, pc, *_):
        c = p.get(CURRENT)
        if pc == WAIT:
            waits.append((p.reg(ARGS[0]), c, p.get(c + ACTOR), p.get(c + STREAM)))
        if pc == BIND:
            frames.append((p.reg(ARGS[0]), p.reg(ARGS[1]), c, p.get(c + ACTOR)))
    for pc in (BIND, WAIT):
        p.cpu.hook_add(UC_HOOK_CODE, visit, begin=pc, end=pc)
    return waits, frames


def timing(rom, bank):
    # Same stream, different scheduling and end rules.
    for entry, args, offsets, cursor in (
        (0x80031070, (5,), [(4, 12)], 16),
        (0x800316AC, (5, 4), [(5, 8), (5, 12), (5, 16), (5, 20)], 20),
    ):
        p = setup(rom, bank, [5, 0x500, 0x504, 0, 0x508])
        waits, frames = observe(p)
        p.run(entry, args=args, stubs={WAIT: 0, BIND: 0})
        require(waits == [(n, PARENT, OBJECT, SCRIPT + pos) for n, pos in offsets]
                and p.get(PARENT + STREAM) == SCRIPT + cursor, ("waits", waits))
        require([f[1] - RESOURCE for f in frames] == [0x500, 0x504, 0x508][:2 + (cursor == 20)],
                "inline and ordinary binds")

    # Stock action 620 selects primary 37. Exercise that caller too.
    p = setup(rom, bank)
    waits, frames = observe(p)
    p.run(0x8005578C, end=0x800328FC, stubs={WAIT: 0})
    start = RESOURCE + word(bank, 37 * 4)
    require(waits == [(5, PARENT, OBJECT, start + 4*i) for i in range(1, 17)]
            and len(frames) == 14 and p.get(PARENT + 0x6AA, 2) == 0x620,
            ("action 620", len(frames), waits))

    p = setup(rom, bank, [6, 1, 0xABCD0003, 5, 0x500, 0])
    p.run(0x80031724, args=(2,))
    for remaining in (3, 2, 1, 3):
        p.run(0x8003174C, stubs={BIND: 0})
        require((p.get(PARENT + 0x6A6, 2), p.get(PARENT + 0x6A8, 2),
                 p.get(PARENT + STREAM)) == (3, remaining, SCRIPT + 20),
                "period override and parked terminator")
    require(p.run(ADVANCE, args=(OBJECT,))[0] == END
            and p.get(PARENT + STREAM) == SCRIPT + 24, "explicit terminator")


def paired(rom, bank):
    p = setup(rom, bank, [0, 0x500, 5, 0x600, 0])
    waits, frames = observe(p)
    p.put(PARENT + 0x718, SCRIPT + 8)
    p.run(0x80031108, args=(7,), stubs={WAIT: 0, BIND: 0})
    require(waits == [(7, PARENT, OBJECT, SCRIPT + 4)]
            and frames == [(VICTIM, RESOURCE + 0x600, OTHER, VICTIM),
                           (OBJECT, RESOURCE + 0x500, PARENT, OBJECT)]
            and p.get(PARENT + 0x718) == SCRIPT + 20 and p.get(CURRENT) == PARENT
            and p.get(OTHER + STREAM) == SCRIPT + 0x80,
            "only the second result ends the pair")
    result = p.run(0x8005BF44, args=(1, 10))[0]
    require(result == RESOURCE + word(bank, 0x104 + 40)
            and p.get(CURRENT) == PARENT and p.get(OTHER + STREAM) == SCRIPT + 0x80,
            "resolve without retaining the borrowed cursor")

    p = setup(rom, bank, [0, 0x500, 0])
    waits, _ = observe(p)
    p.put(PARENT + 0x718, SCRIPT + 4)
    p.run(0x8003115C, args=(7,), stubs={WAIT: 0, BIND: 0})
    require(waits == [(6, PARENT, VICTIM, SCRIPT + 8)]
            and p.get(PARENT + ACTOR) == OBJECT and p.get(PARENT + STREAM) == SCRIPT
            and p.get(PARENT + 0x718) == SCRIPT + 12, "borrow across the wait")

    for token, ret, n in ((12, END, 4), (14, FRAME, 3)):
        p = setup(rom, bank, [token, 5, 0x600, 0])
        p.put(PARENT + 0x648, VICTIM)
        _, frames = observe(p)
        value = p.run(ADVANCE, args=(OBJECT,), stubs={BIND: 0})[0]
        require(value == ret and frames == [(VICTIM, RESOURCE + 0x600, PARENT, OBJECT)]
                and p.get(PARENT + STREAM) == SCRIPT + 4*n and p.get(PARENT + ACTOR) == OBJECT,
                ("recursive frame", token))


def placement(rom, bank):
    # Token 10 uses the same table as 3/4 but different arithmetic.
    for token in (3, 4, 10):
        for mirror in (0, 0x10):
            p = setup(rom, bank, [token, 0xABCDFFEE if token == 3 else 0xFFEE000A, 0x500])
            p.put(0x802C0FA8, TRACK)
            p.put(OBJECT + 0xDC, 2)
            p.put(OBJECT + 0xE0, 0x10000)
            p.put(OBJECT + 0x8C, mirror, 2)
            p.put(VICTIM + 0xE0, 0x23000)
            p.put(VICTIM + 0x30, 0x1000)
            p.put(TRACK + 0x270 + 0x194 + 4, 0xD1)
            p.run(ADVANCE, args=(OBJECT,), stubs={BIND: 0})
            dx = 14 if mirror else -14
            dy = 0 if token == 3 else 8
            if token == 10:
                x = 0x23000 + (dx >> 4)*0xD1
                y = 0x1000 + (dy << 8)
            else:
                x = 0x10000 + ((((dx << 4)*0xD1) & 0xFFFFFFFF) >> 8)
                y = dy << 8
            require((p.get(OBJECT + 0xE0), p.get(OBJECT + 0x30)) == (x, y)
                    and p.get(OBJECT + 0xF0) == (token == 10), ("path", token, mirror))
    for side in (0, 1):
        p = setup(rom, bank, [10, 0x0014000A, 0x500])
        p.put(PARENT + 0x6AE, side, 2)
        p.put(OBJECT + 0x2C, 0x700)
        p.put(VICTIM + 0x2C, 0x5000)
        p.run(ADVANCE, args=(OBJECT,), stubs={BIND: 0})
        require(p.get(OBJECT + 0x2C) == 0x6000 + side*0x700
                and p.get(OBJECT + 0x30) == 0x800, ("free", side))
    # Stock slot 38, then the post-path portion of the draw/update loop.
    for result, step, above, reset, clamped in (
        (1, 0, True, False, False), (1, 0, True, True, True),
        (1, 1, True, True, False), (2, 0, True, True, False),
        (2, 1, False, False, True),
    ):
        p = setup(rom, bank)
        p.run(0x8002FE54, args=(0, 38))
        p.run(ADVANCE, args=(OBJECT,))
        require(p.get(OBJECT + 0xF0) == 1, "placement marker")
        if reset:
            p.put(PARENT + STREAM, SCRIPT)
            p.run(ADVANCE, args=(OBJECT,))
        p.put(OBJECT + 0x10, step)
        p.put(0x802E73DC, OBJECT)
        y = p.get(OBJECT + 0x30)
        floor = (y + (1 if above else -1)) & 0xFFFFFFFF
        p.put(STACK + 0x98, floor)
        p.reg(UC_MIPS_REG_S1, OBJECT)
        p.reg(UC_MIPS_REG_V0, result)
        p.run(0x80018258, end=0x800182C0)
        require(p.get(OBJECT + 0x30) == (floor if clamped else y), "floor condition")


def allocation(rom, bank):
    for token, pos, offset, size, value, pc in (
        (11, 0xDB8, 0x9C, 2, 0x24, 0x800309A0),
        (16, word(bank, 41 * 4), 0xA3, 1, 0x5A, 0x80030BB0),
    ):
        require(word(bank, pos) == token, "stock script entry")
        for mode in ("success", "writable", "protected"):
            p = setup(rom, bank)
            p.put(PARENT + STREAM, RESOURCE + pos)
            p.put(OBJECT + 0xA0, 0x5A, 1)
            p.put(FREE_ACTOR, CHILD if mode == "success" else 0)
            if mode == "protected":
                p.cpu.mem_protect(0, 4096, UC_PROT_READ)
            if mode != "success":
                try:
                    p.run(ADVANCE, end=pc + 4, args=(OBJECT,))
                    require(mode == "writable" and p.get(offset, size) == value, "first store")
                except UcError as exc:
                    require(mode == "protected" and exc.errno == UC_ERR_WRITE_PROT
                            and p.reg(UC_MIPS_REG_PC) == pc and p.get(offset, size) == 0,
                            ("protection", exc))
                require(p.get(PARENT + (0x714 if token == 11 else 0x650)) == 0
                        and p.get(PARENT + ACTOR) == (0 if token == 11 else OBJECT)
                        and p.get(PARENT + STREAM) == RESOURCE + pos + 4, "published before store")
                continue
            result = p.run(ADVANCE, args=(OBJECT,), stubs={0x8001C528: 0x141})[0]
            require(p.get(LIST) == CHILD and p.get(PARENT + ACTOR) == OBJECT
                    and p.get(CHILD + 0x7C) == CHILD + 0x108 and p.get(FREE_ACTOR) == 0,
                    "single successful allocation")
            if token == 11:
                require(result == END and p.get(PARENT + 0x648) == p.get(PARENT + 0x714) == CHILD
                        and p.get(CHILD + 0x9C, 2) == 0x24 and p.get(CHILD + 0x9E, 2) == 0xC1,
                        "resource helper")
            else:
                require(result == FRAME and p.get(PARENT + 0x650) == CHILD
                        and p.get(CHILD + 0x74) == RESOURCE + word(bank, pos+4)
                        and p.get(OBJECT + 0x74) == RESOURCE + word(bank, pos+8)
                        and p.get(CHILD + 0xFC, 2) == 128, "double bind")
                p.put(PARENT + 0x6BC, 0x1000, 2)
                p.run(ADVANCE, args=(OBJECT,))
                require(p.get(PARENT + 0x650) == CHILD and p.get(CHILD + 0xFC, 2) == 32
                        and p.get(CHILD + 0x64) & 0x2000, "reuse and Eye state")


def throw_dispatch(rom, bank, victim_first, interrupt):
    # Real dispatcher and context switches. Both actor banks use file 87
    # for a controlled pairing, not an assertion about encounter selection.
    p = fixture(rom)
    p.cpu.mem_write(phys(RESOURCE), bank)
    second = p.run(CLONE, args=(3, RETURN))[0]
    require(second == POOL + STRIDE, "second controller")
    caster, victim = (second, POOL) if victim_first else (POOL, second)
    p.put(PLAYER, caster)
    p.put(0x802E73DC, OBJECT)
    p.put(0x802C194C, victim)
    for c, a in ((caster, OBJECT), (victim, VICTIM)):
        p.put(c + ACTOR, a)
        p.put(c + STREAM, SCRIPT)
        p.put(a + 0x98, RESOURCE)
        p.put(a + 0x64, 2)
        p.put(a + 0x7C, a + 0x108)
    p.put(caster + 8, 0x8005B208)
    p.put(caster + 0x6DA, 1, 2)
    p.put(victim + 0x6DA, 900, 2)
    p.put(victim + 0x6B4, 0x700)
    stubs = {0x80064B00: 0, 0x80064FA4: 0, 0x80034658: 0}
    holds, steps, releases = [], [], []
    hold, release, neutral = 0x8005BBD8, 0x8005B8FC, 0x800328FC

    def visit(cpu, pc, *_):
        if pc == hold:
            holds.append(tick)
        elif pc == 0x800318E4:
            steps.append((tick, p.get(caster+0x718)))
        elif pc == 0x8005BB30:
            releases.append((tick, p.reg(ARGS[0])))
    for pc in (hold, 0x800318E4, 0x8005BB30):
        p.cpu.hook_add(UC_HOOK_CODE, visit, begin=pc, end=pc)
    for tick in range(41):
        if interrupt and tick == 8:
            p.put(caster+0x6AA, 0x505, 2)
        stop = neutral if interrupt else release
        if (interrupt and tick == 8) or (not interrupt and tick == 39 + victim_first):
            p.run(DISPATCH, end=stop, stubs=stubs, count=160000)
            break
        p.run(DISPATCH, stubs=stubs, count=160000)
        require(p.get(victim+0x718) == 0x504 and p.get(caster+0x714) == VICTIM
                and p.get(caster+0x640) == victim and p.get(victim+0x640) == caster,
                "pair links and token")
        if tick < 39:
            require(p.get(victim+STREAM) == SCRIPT, "restoration before release")
    require(holds == [int(victim_first)] and p.get(CURRENT) == victim, "dispatch order")
    if interrupt:
        require(not releases and p.get(VICTIM+0x30) == 0x700
                and p.get(victim+STREAM) == SCRIPT, "changed action ends hold")
    else:
        first = RESOURCE + word(bank, 38*4)
        require(steps == list(zip((7, 15, 21, 27, 33, 39), range(first, first+72, 12)))
                and releases == [(39, release)] and p.get(victim+0x6B2, 2) == 1
                and p.get(victim+STREAM) == p.get(caster+0x718) == first+64,
                ("release cursor", steps, releases))


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("rom")
    rom = read_rom(ap.parse_args().rom)
    bank = payload(rom, "87")
    timing(rom, bank)
    paired(rom, bank)
    for first in (False, True):
        for interrupted in (False, True):
            throw_dispatch(rom, bank, first, interrupted)
    placement(rom, bank)
    allocation(rom, bank)
    print("Animation timing, four throw dispatch cases, controller loans, path placement and two first-store probes passed")
