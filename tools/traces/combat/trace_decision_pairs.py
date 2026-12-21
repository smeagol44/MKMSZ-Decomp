"""Independent N64 / US PS1 entry evidence, including the repeated decisions.

Run after make census. The tests execute bounded private slices, without
requiring a live caller for any of the unreferenced entries.
"""

import argparse
import struct

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_PC, UC_MIPS_REG_RA

from held_boundaries import report
from layout import read_rom, require
from ports import JR, load_ps
from traces.actors.trace_resident_pairs import ACTOR, CTRL, DATA, K0, MASK, OTHER, call, machine

# Exclusive ends, recovered separately in each image.
PAIRS = {
    0x80007D08: (0x80007DAC, 0x8001A840, 0x8001A8F8),
    0x800085F0: (0x80008604, 0x8001B1DC, 0x8001B1F4),
    0x80008604: (0x80008618, 0x8001B1F4, 0x8001B20C),
    0x80008618: (0x80008650, 0x8001B20C, 0x8001B258),
    0x800086BC: (0x800086C4, 0x8001B2D8, 0x8001B2E0),
    0x80008738: (0x80008740, 0x8001B364, 0x8001B36C),
    0x8000877C: (0x800087A4, 0x8001B3A8, 0x8001B3D8),
    0x800087F0: (0x80008818, 0x8001B41C, 0x8001B44C),
    0x80008A8C: (0x80008AC4, 0x8001B6BC, 0x8001B6F4),
    0x80008E74: (0x80008E7C, 0x8001BAD0, 0x8001BAD8),
    0x80009420: (0x80009490, 0x8001C044, 0x8001C088),
}


def bounds(rom):
    plan = [dict(scope="global", entry=f"{a:08X}", bytes=b-a) for a, (b, _, _) in PAIRS.items()]
    for row in report(rom, plan):
        require(set(row["hold_reason"].split(",")) <=
                {"manual-review", "no-entry-lead", "no-successor-anchor"}, row)


def extent(m, a):
    end, other, tail = PAIRS[a]
    return (other, tail) if m.ps else (a, end)


def half(m, addr, value):
    m.cpu.mem_write(addr, struct.pack(m.fmt+"H", value))


def read_half(m, addr):
    return struct.unpack(m.fmt+"H", m.cpu.mem_read(addr, 2))[0]


def check_layout(m):
    # Between the animation setup and the other-player action tests there
    # are two identical getters, the conditional copy and three
    # constant-return predicates. Check every boundary in order.
    if m.ps:
        edges = [0x1B1DC, 0x1B1F4, 0x1B20C, 0x1B258, 0x1B278, 0x1B2A0,
                 0x1B2D0, 0x1B2D8, 0x1B2E0, 0x1B300, 0x1B364, 0x1B36C,
                 0x1B3A8, 0x1B3D8, 0x1B41C, 0x1B44C]
        empty = 0x1BAD0
    else:
        edges = [0x85F0, 0x8604, 0x8618, 0x8650, 0x8668, 0x8690,
                 0x86B4, 0x86BC, 0x86C4, 0x86E4, 0x8738, 0x8740,
                 0x877C, 0x87A4, 0x87F0, 0x8818]
        empty = 0x8E74
    for left, right in zip(edges, edges[1:]):
        code = m.read(left, (right - left) // 4)
        require(code.count(JR) == 1 and code[-2] == JR, hex(left))
    width = (edges[1] - edges[0]) // 4
    require(m.read(edges[0], width) == m.read(edges[1], width), "repeated getter")
    # The empty routine lies between a conditional call and argument
    # transfer and a wrapper that calls the same fallback as the stream.
    offset = 0x300 if m.ps else 0x600
    tail = m.read(empty - 28, 7)
    require([w & 0xFFFF for w in tail if w >> 26 in (35, 43)] ==
            [offset + 0x98, offset + 0x94, offset + 0x114, 16, offset + 0x118],
            "neighbor transfer")
    stream_end = extent(m, 0x80007D08)[1] - K0
    require(m.read(empty+16, 1) == m.read(stream_end-24, 1), "fallback call")
    require(m.read(empty, 2) == (JR, 0), "empty body")


def stream(m, offset):
    start, end = extent(m, 0x80007D08)
    select, wait, poll, finish = ((0x80041D78, 0x800389B8, 0x8001B780, 0x8001E83C) if m.ps else
                                   (0x8002FE54, 0x80028794, 0x80008B48, 0x8000B830))
    events = []

    def service(cpu, pc, *_):
        if pc not in (select, wait, poll, finish):
            return
        events.append(pc)
        if pc == select:
            require(cpu.reg_read(UC_MIPS_REG_A0) == 0 and cpu.reg_read(UC_MIPS_REG_A1) == 33,
                    "stream selection")
        if pc == wait:
            require(cpu.reg_read(UC_MIPS_REG_A0) == 1, "wait")
        if pc == poll and events.count(poll) == passes:
            m.write(DATA, [0])
        cpu.reg_write(UC_MIPS_REG_PC, cpu.reg_read(UC_MIPS_REG_RA))

    hook = m.cpu.hook_add(UC_HOOK_CODE, service)
    try:
        for kind, period, passes in ((0, 1, 1), (0x15, 6, 1), (0x17, 0xFFF, 3)):
            events.clear()
            m.write(CTRL + offset + 0x118, [K0 + DATA + 4])
            m.write(CTRL + offset + 0xE4, [K0 + DATA])
            m.write(DATA, [1])
            half(m, ACTOR + 0x78, kind)
            half(m, DATA + 4 + 2*kind, period)
            half(m, CTRL + offset + 0xA4, 0xFFFF)
            call(m, start, end)
            require(events == [select] + [wait, poll]*passes + [finish], "service order")
            require(m.read(CTRL + offset + 0xF0, 2) == (start, period), "self and ticks")
            timer = period - passes if period == 0xFFF else period
            actual = [read_half(m, CTRL + offset + k) for k in (0xA4, 0xA6, 0xA8, 0xAA)]
            require(actual == [0, period, timer, 0x309], "rate and action")
    finally:
        m.cpu.hook_del(hook)


def decisions(m):
    def run(a, *args):
        return call(m, *extent(m, a), *args)

    offset = 0x300 if m.ps else 0x600
    c = CTRL + offset
    m.write(c + 0x3C, [K0 + ACTOR, K0 + OTHER])
    for flag in (0, 0x10, 0xFFFF):
        half(m, ACTOR + 0x8C, flag)
        m.write(c + 0x108, [0xA1020304, 0x04050607])
        for a in (0x800085F0, 0x80008604):
            require(run(a) == 0xA1020304, "getter")
        expected = 0x04050607 if flag & 0x10 else 0xA1020304
        require(run(0x80008618) == expected and m.read(c+0x108, 1)[0] == expected, "copy")
    for a in (0x800086BC, 0x80008738):
        require(run(a) == 0x4000, "predicate")
    for x in (0, 1, 2, 3, 0xFFFF):
        half(m, OTHER + offset + 0xDE, x)
        half(m, ACTOR + 0x78, x)
        require(run(0x8000877C) == (0x8000 if x == 2 else 0x4000), "controller halfword")
        for arg in (0, 0x10002, 0xFFFF):
            require(run(0x800087F0, arg) == (0x8000 if x == (arg & 65535) else 0x4000), "kind")
    for player in (0, K0 + CTRL, K0 + OTHER):
        m.write(0xD7F88 if m.ps else 0x2C1AC0, [player])
        for action in (0, 1, 0x503):
            half(m, OTHER + offset + 0xAA, action)
            require(run(0x80008A8C) == (0x4000 if player == K0 + OTHER and action else 0x8000),
                    "other player")
    run(0x80008E74)
    for x in (-0x80000000, -0x1E148, -0x1E147, -1, 0, 1, 0x1E147, 0x1E148, 0x7FFFFFFF):
        m.write(ACTOR + 0x18, [x & MASK])
        result = run(0x80009420)
        require(m.read(c+0xF4, 1)[0] == x & MASK, "copy into arg0")
        require(result == (0x8000 if abs(x) <= 0x1E147 or x == -0x80000000 else 0x4000),
                "wrapped magnitude")
    stream(m, offset)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    parser.add_argument("ps_zip")
    args = parser.parse_args()
    rom = read_rom(args.rom)
    exe, _ = load_ps(args.ps_zip)
    for ps in (False, True):
        m = machine(rom, exe, ps)
        check_layout(m)
        decisions(m)
    bounds(rom)
    print("PASS: 11 paired decisions, N64 census and independent instruction slices on both images")


if __name__ == "__main__":
    main()
