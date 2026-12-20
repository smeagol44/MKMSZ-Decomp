"""Bounded paired checks for the post-return action helpers. No game boot."""
import argparse
import struct

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import (UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_A2,
                                UC_MIPS_REG_A3, UC_MIPS_REG_PC, UC_MIPS_REG_RA,
                                UC_MIPS_REG_SP, UC_MIPS_REG_V0)

from behavior import Machine, RETURN
from layout import read_rom, require
from ports import load_ps


CTRL, ACTOR, DATA = 0x180000, 0x184000, 0x188000
K0, TEST, ACTION = 0x80000000, 0x80190000, 0x80190010


def half(m, address, value):
    m.cpu.mem_write(address, struct.pack(m.fmt + "H", value))


def call(m, entry, *args):
    m.cpu.reg_write(UC_MIPS_REG_SP, 0x801D0000)
    m.cpu.reg_write(UC_MIPS_REG_RA, RETURN)
    for reg, value in zip((UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_A2, UC_MIPS_REG_A3), args):
        m.cpu.reg_write(reg, value)
    m.cpu.emu_start(entry, RETURN, count=1000)
    require(m.cpu.reg_read(UC_MIPS_REG_PC) == RETURN, ("instruction limit", hex(entry)))
    return m.cpu.reg_read(UC_MIPS_REG_V0)


def facing(m):
    sentinel, player, base, entry = ((0xD7E94, 0xD7E04, 0x300, 0x80046D58) if m.ps else
                                     (0x111EAC, 0x2E73DC, 0x600, 0x8003433C))
    m.write(player, [K0 + ACTOR])
    m.write(ACTOR + 0x2C, [0])
    for render, targets, expected in [
        (16, [], 0x8000),
        (0, [(2, 0, -0x20000)], 0x8000),
        (0, [(2, 0, -0x1FFFF)], 0x4000),
        (0, [(1, 0, 0), (2, 0x502, 0), (6, 0, 0), (5, 0, -8)], 0x4000),
        (0, [(3, 0, -1), (2, 0, 1)], 0x4000),
        (16, [(3, 0, 5), (4, 0, -1)], 0x8000),
        (16, [(5, 0, 0)], 0x4000),
        (0, [(2, 0, -0x80000000), (3, 0, 0)], 0x4000),
    ]:
        half(m, ACTOR + 0x8C, render)
        link = sentinel
        for i, (kind, action, x) in enumerate(targets):
            ctrl, actor = CTRL + i * 0x800, ACTOR + (i+1) * 0x200
            m.write(link, [K0 + ctrl])
            half(m, ctrl + base + 0xD8, kind)
            half(m, ctrl + base + 0xAA, action)
            m.write(ctrl + base + 0xE0, [K0 + actor])
            m.write(actor + 0x2C, [x & 0xFFFFFFFF])
            link = ctrl
        m.write(link, [0])
        require(call(m, entry) == expected, ("facing", m.ps, render, targets))


def dispatch(m):
    wait, park, terminate, scan, timed, install = (
        (0x800389B8, 0x80046FAC, 0x800386F8, 0x80073258, 0x80064934, 0x8007272C) if m.ps else
        (0x80028794, 0x80034550, 0x80028564, 0x8004A7B0, 0x8003CBF4, 0x80049D14))
    events = []

    def intercept(cpu, pc, size, data):
        if pc == wait:
            events.append(cpu.reg_read(UC_MIPS_REG_A0))
        elif pc == install:
            events.append((cpu.reg_read(UC_MIPS_REG_A0), cpu.reg_read(UC_MIPS_REG_A1)))
        else:
            events.append(pc)
        if pc == TEST:
            cpu.reg_write(UC_MIPS_REG_V0, test_result)
        stop = pc in (terminate, install) or (pc == wait and len(events) == 3)
        cpu.reg_write(UC_MIPS_REG_PC, RETURN if stop else cpu.reg_read(UC_MIPS_REG_RA))

    for pc in (wait, terminate, install, TEST, ACTION):
        m.cpu.hook_add(UC_HOOK_CODE, intercept, begin=pc, end=pc)
    call(m, park)
    require(events == [4096] * 3, ("park", m.ps, events))

    # Real mask checks with a zero sequence limit. Only the second record has a test.
    for i, masks in enumerate([(4, 8), (8, 4), (0, 0)]):
        p = DATA + i * 44
        half(m, p, masks[0])
        half(m, p + 2, masks[1])
        m.write(p + 8, [TEST if i == 1 else 0, ACTION, 0])
    for who, held, test_result, expected in [
        (0, 8, 0x4000, [TEST, terminate]), (1, 8, 0x4000, [ACTION]),
        (0, 4, 0x8000, [ACTION]), (1, 4, 0x8000, [TEST, ACTION]), (1, 12, 0, []),
    ]:
        half(m, (0xD7F6C + 2 * who) if m.ps else (0xBF2EE - 2 * who), held)
        events.clear()
        call(m, scan, who, K0 + DATA)
        require(events == expected, ("scan", m.ps, who, held, events))

    m.write(0xD8118 if m.ps else 0x2ECE20, [K0 + CTRL])
    m.write(CTRL + (0x3E0 if m.ps else 0x6E0), [K0 + ACTOR])
    m.write(0xD8284 if m.ps else 0x2C0CE8, [0x10001])
    for kind in (*range(9), 0xFFFF):
        for timestamp, limit, passed in [(0, 1919, True), (0, 1920, False),
                                         (0xFFFF, 1, True), (0xFFFF, 2, False)]:
            half(m, DATA, timestamp)
            events.clear()
            call(m, timed, kind, ACTION, K0 + DATA, limit)
            mode = kind if kind < 8 else 0
            expected = [(mode, ACTION)] if passed and mode < 2 else []
            require(events == expected, ("timed", m.ps, kind, timestamp, limit, events))


def approach(code, kind, direction, ready):
    """Drive the N64 dispatch, child installer and player reaction separately."""
    m = Machine(code, False)
    parent, child, player = CTRL, CTRL + 0x800, CTRL + 0x1000
    target, actor = ACTOR, ACTOR + 0x200
    m.write(0x111EAC, [K0 + parent])
    m.write(0x111DC8, [K0 + child])
    m.write(parent, [K0 + player])
    m.write(parent + 0x6E0, [K0 + target])
    m.write(player + 0x6E0, [K0 + actor])
    m.write(0x2C1AC0, [K0 + player])
    m.write(0x2E73DC, [K0 + actor])
    half(m, 0x2C1A86, 2)
    half(m, target + 0x78, 0x1B)
    half(m, actor + 0x8C, 16 if direction < 0 else 0)
    half(m, parent + 0x6D8, kind)
    half(m, player + 0x6D8, 1)
    half(m, player + 0x6AA, 0x303)
    waits, phases = [], []

    def intercept(cpu, pc, size, data):
        arg = cpu.reg_read(UC_MIPS_REG_A0)
        if pc == 0x80028794:
            if current == parent:
                cpu.reg_write(UC_MIPS_REG_PC, RETURN)
                return
            waits.append(arg)
            n = len(waits)
            if n == ready:
                half(m, parent + 0x6AA, 0x303)
            if n in (ready + 1, ready + 2):
                require(m.read(actor + 0x14, 1)[0] == (direction * 0x50000) & 0xFFFFFFFF,
                        ("speed", kind, direction, ready, n))
                distance = 0x6E01 if n == ready + 1 else 0x6E00
                m.write(target + 0x2C, [(direction * distance) & 0xFFFFFFFF])
        if pc == 0x80031070 and current == player:
            phases.append(arg)
        restore = pc in (0x8007CB84, 0x8007CA9C)
        cpu.reg_write(UC_MIPS_REG_PC, RETURN if restore else cpu.reg_read(UC_MIPS_REG_RA))

    for addr in (0x8007CB84, 0x8007CA9C, 0x80028794, 0x80053028, 0x80031EF0,
                 0x8002FE54, 0x8003174C, 0x80031070, 0x80064FA4, 0x80064B98):
        m.cpu.hook_add(UC_HOOK_CODE, intercept, begin=addr, end=addr)
    current = parent
    m.write(0x2ECE20, [K0 + parent])
    call(m, 0x80056D50)
    require(m.read(parent + 8, 1)[0] == 0x80044874, "dispatch")
    call(m, 0x80044874)
    require(m.read(child + 8, 1)[0] == 0x800447BC, "clone")
    current = child
    m.write(0x2ECE20, [K0 + child])
    call(m, 0x800447BC)
    require(m.read(player + 8, 1)[0] == 0x80044598, "player installation")
    current = player
    require(waits == [1], ("installer wait", waits))
    waits.clear()
    m.write(0x2ECE20, [K0 + player])
    if ready > 20:
        half(m, parent + 0x6AA, 0)
    call(m, 0x80044598)
    require(waits == [1] * (ready + 2) + [20, 40] and phases == [3, 3, 4, 8], (waits, phases))
    require(m.read(parent + 8, 1)[0] == 0x800443B0, "other installation")
    require(m.read(actor + 0x14, 1)[0] == 0, "stop")
    require(m.read(target + 0x8C, 1)[0] >> 16 == (16 if direction > 0 else 0), "opposite facing")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("rom")
    parser.add_argument("archive")
    args = parser.parse_args()
    for machine in (Machine(read_rom(args.rom)[0x1000:0xB4FC0], False),
                    Machine(load_ps(args.archive)[0], True)):
        facing(machine)
        dispatch(machine)
    print("54 paired facing, wait, mask and action cases passed")
    code = read_rom(args.rom)[0x1000:0xB4FC0]
    for kind in range(2, 6):
        for direction in (-1, 1):
            for ready in (20, 23):
                approach(code, kind, direction, ready)
    print("16 synthetic N64 approach chains passed")
