"""Replay Fire wall hits and carry a private stack pattern through the stock WESS queue."""
from argparse import ArgumentParser
from struct import iter_unpack, unpack_from

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_RA, UC_MIPS_REG_SP

from engine_contracts import (
    ARGS, CONTROLLER_COUNT, CURRENT, FREE_CONTROLLER, OBJECT, PARENT, POOL,
    QUEUE_COUNT, QUEUE_CURSOR, QUEUE_FULL, QUEUE_OPCODES, QUEUE_PAYLOAD,
    SENTINEL, STACK, STRIDE, Probe, phys,
)
from layout import layout, read_rom, require
from traces.stages.trace_fire_geometry import SCENE, WAIT, WALLS, tables
from workpkg import closing_jump_target, epilogue_word, tail_references

STATUS, DRAIN = 0x80064E90, 0x80084718
STATE, TABLE, ENTRIES = 0x80380000, 0x80380400, 0x80381000
SLOT, TRACK, INDICES = STATE + 0x100, STATE + 0x200, STATE + 0x300
FRAME, CHILD, BOUNDS = STACK - 0x70, POOL + STRIDE, OBJECT + 0x200
SOUND, CLAIM = 0x80064C18, 0x8007EC4C
STUBS = {SOUND: 0, CLAIM: 0, 0x80015FD8: 0, 0x800008D4: 0, 0x800008DC: 0,
         0x80083C3C: 0, 0x80083C7C: 0}
ID, TAG = 0x1C1, 17


def boundaries(rom):
    scope = "overlay_fire"
    region = next(r for r in layout()[0] if r.name == scope)
    delta = region.vma - region.start
    tail, end = 0x802EF520, 0x802EF538
    require(closing_jump_target(rom[WALLS-delta:tail-delta], WALLS) == 0x802EEFBC, "back edge")
    words = [w for w, in iter_unpack(">I", rom[tail-delta:end-delta])]
    require(len(words) == 6 and all(map(epilogue_word, words)), "epilogue")
    require([i for i, w in enumerate(words) if w == 0x03E00008] == [4], "return")
    refs = tail_references(rom, scope, tail-4, end, set(range(tail-delta, end-delta, 4)))
    require(not refs, ("independent delay or tail reference", refs))


def prepare(rom):
    p = Probe(rom)
    tables(p, rom)
    require(p.get(0x800A1730 + 10*0x17A, 2) == ID, "wall sequence")
    p.put(CURRENT, PARENT)
    p.put(SENTINEL, PARENT)
    p.put(PARENT, POOL)
    p.put(POOL + 0x6E0, OBJECT)
    p.put(0x802C1AC0, POOL)
    p.put(0x802E73DC, OBJECT)
    p.put(OBJECT + 0x7C, BOUNDS)
    p.put(FREE_CONTROLLER, CHILD)
    p.put(CONTROLLER_COUNT, 2, 2)
    # Synthetic single loaded event. The resident query checks the event
    # count and nonzero track pointer independently of its slot scan.
    p.put(0x800A7F88, 1)
    p.put(0x800BCE08, ID + 1)
    p.put(0x800BA54C, STATE)
    p.put(0x800A8017, 1, 1)
    p.put(STATE + 0xC, TABLE)
    p.put(TABLE + 0x20, ENTRIES)
    p.put(ENTRIES + 16*ID + 12, TRACK)
    p.put(STATE + 0x18, SLOT)
    p.put(STATE + 0x1C, TRACK)
    p.put(STATE + 10, 1, 1)
    p.put(SLOT + 2, ID, 2)
    p.put(SLOT + 4, 1, 1)
    p.put(SLOT + 8, TAG)
    p.put(SLOT + 12, INDICES)
    p.put(TRACK + 15, 0x81, 1)
    p.put(QUEUE_COUNT, 0)
    p.put(QUEUE_FULL, 0)
    p.put(QUEUE_CURSOR, QUEUE_PAYLOAD)
    return p


def activate(p, tag=TAG):
    p.put(STATE + 4, 1, 1)
    p.put(SLOT, 0x8001, 2)
    p.put(SLOT + 8, tag)
    p.put(TRACK, 0x80, 1)


def wall(p, i=0):
    k = p.get(0x802F10D0 + 2*i, 2)
    return (k, *unpack_from(">ii", p.cpu.mem_read(phys(SCENE + 8 + 60*k), 8)))


def stack(p, selector):
    raw = bytearray([0xA5] * 20)
    raw[:4] = (16).to_bytes(4, "big")
    raw[10] = selector
    p.cpu.mem_write(phys(FRAME + 64), bytes(raw))
    return raw


def update(p, index, expected):
    data = QUEUE_PAYLOAD + index * 24
    require(p.get(QUEUE_COUNT) == index + 1 and p.get(QUEUE_OPCODES + index, 1) == 11 and
            p.get(data) == TAG and p.cpu.mem_read(phys(data + 4), 20) == expected,
            ("queued tag and full packet", index))


def first_send(rom, selector, tag=TAG):
    p = prepare(rom)
    activate(p, tag)
    expected = stack(p, selector)
    # The left edges coincide but health is zero. All walls stay enabled.
    p.put(OBJECT + 0x2C, (wall(p)[1] - 18) * 256)
    p.run(WALLS, end=WAIT, stubs=STUBS)
    require(p.reg(ARGS[0]) == 2 and all(p.get(0x800C2458 + wall(p, i)[0], 1) == 1
                                       for i in range(7)), "seven enabled walls")
    expected[4] = 127
    update(p, 0, expected)
    p.run(DRAIN, stubs=STUBS)
    selected = bool(0x81 & (1 << (selector & 31))) and tag == TAG
    require(p.get(TRACK, 1) == (0xC0 if selected else 0x80) and p.get(QUEUE_COUNT) == 0,
            ("five-bit selector and tag filter", selector, tag))


def constructed(rom):
    p = prepare(rom)
    raw = stack(p, 63)
    x = wall(p)[1] - 18
    p.put(OBJECT + 0x2C, (x - 2031) * 256)
    calls = []

    def claim(cpu, pc, *_):
        calls.append((*map(p.reg, ARGS), p.get(p.reg(UC_MIPS_REG_SP) + 16)))

    p.cpu.hook_add(UC_HOOK_CODE, claim, begin=CLAIM, end=CLAIM)
    p.run(WALLS, end=WAIT, stubs=STUBS)
    require(calls == [(ENTRIES + 16*ID, ID, TAG, 0, FRAME + 64)], "setup call")
    raw[:6], raw[8:10] = b"\0\0\0\x0B\x01\0", b"\0\0"
    update(p, 0, raw)
    activate(p)
    p.put(OBJECT + 0x2C, x * 256)
    p.run(p.reg(UC_MIPS_REG_RA), end=WAIT, stubs=STUBS)
    raw[4] = 127
    update(p, 1, raw)
    require(len(calls) == 1, "retained setup")


def pending_stop(rom):
    p = prepare(rom)
    activate(p)
    x = wall(p)[1] - 18
    p.put(OBJECT + 0x2C, (x - 2032) * 256)
    p.run(WALLS, end=WAIT, stubs=STUBS)
    require(p.get(QUEUE_COUNT) == 1 and p.get(QUEUE_OPCODES, 1) == 1 and
            p.get(QUEUE_PAYLOAD) == ID and p.get(SLOT, 1) == 0x88, "queued stop")
    require(p.run(STATUS, args=(0x17A,), stubs=STUBS)[0] == 3, "pending stop still active")


def contact(rom, i, dx, dy, height, reaction):
    p = prepare(rom)
    activate(p)
    raw = stack(p, 32)
    k, x, y = wall(p, i)
    p.put(POOL + 0x654, 100, 2)
    p.put(OBJECT + 0x2C, x * 256 + dx)
    p.put(OBJECT + 0x30, ((y + dy) * 256) & 0xFFFFFFFF)
    p.put(BOUNDS + 6, height, 2)
    p.run(WALLS, end=WAIT, stubs=STUBS)
    if reaction:
        require(p.get(POOL + 8) == reaction and p.get(POOL + 0x654, 2) == 88 and
                p.get(0x802E7DFC) == 0x8009F988 and p.get(0x800C2458 + k, 1) == 0 and
                p.reg(ARGS[0]) == 60, "reaction, player input and wall disable")
        require(p.get(PARENT) == CHILD and p.get(CHILD + 0x6E0) == OBJECT and
                p.get(CHILD + 8) == 0x800604CC, "child actor and entry")
        # Remove the effect before the scanner resumes. The cached player
        # box and minimum survive even though the player has moved away.
        p.put(PARENT, POOL)
        p.put(OBJECT + 0x2C, 0)
        p.run(p.reg(UC_MIPS_REG_RA), end=WAIT, stubs=STUBS)
    else:
        require(p.get(POOL + 0x654, 2) == 100 and p.get(PARENT) == POOL and
                p.get(0x800C2458 + k, 1) == 1, "outside boundary")
    require(p.reg(ARGS[0]) == 2, "end of scan")
    raw[4] = 127 - (abs(dx // 256 + 18) >> 4)
    update(p, 0, raw)


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    boundaries(rom)
    for selector in (0, 1, 7, 8, 31, 32, 33, 39, 63, 64, 128, 255):
        first_send(rom, selector)
    first_send(rom, 32, TAG + 1)
    constructed(rom)
    pending_stop(rom)
    for i in range(7):
        contact(rom, i, -66*256, -42, 21, 0x80051280)
        contact(rom, i, 67*256 - 1, 0, 1, 0x80051450)
        contact(rom, i, -66*256 - 1, -42, 21, 0)
        contact(rom, i, 67*256, 0, 1, 0)
    print("Fire epilogue, 13 queue drains, retained setup, pending stop and 28 contact cases passed")
