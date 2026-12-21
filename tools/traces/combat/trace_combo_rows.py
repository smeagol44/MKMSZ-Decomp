"""Bounded combo award, counter-child allocation and display data test.

The controller starts with synthetic health and counters. The hit labels
and award weights come from the stock resident image. No display is drawn.
"""
import argparse

from unicorn import (UC_ERR_WRITE_PROT, UC_HOOK_CODE, UC_HOOK_MEM_WRITE,
                     UC_PROT_EXEC, UC_PROT_READ, UcError)
from unicorn.mips_const import UC_MIPS_REG_PC, UC_MIPS_REG_V0

from engine_contracts import (ARGS, CURRENT, FREE_CONTROLLER, POOL, STRIDE, phys)
from layout import read_rom, require
from traces.stages.trace_earth_successor import EXPERIENCE, TOTAL, WAIT, setup

RESET, SITE, HITS, TALLY = 0x80032D28, 0x80032DC8, 0x80032DDC, 0x80032DE4
DISPLAY, DRAW = 0x80062908, 0x80073E74


def display(p, child, hits, tally):
    # Verify all four text arguments in the first displayed frame.
    p.put(CURRENT, child)
    rows = []

    def capture(cpu, pc, *_):
        text = bytes(cpu.mem_read(phys(p.reg(ARGS[0])), 16)).split(b"\0")[0]
        rows.append((p.reg(ARGS[2]), text))

    p.cpu.hook_add(UC_HOOK_CODE, capture, begin=DRAW, end=DRAW)
    p.run(DISPLAY, WAIT, stubs={DRAW: 0})
    require(rows == [(60, b"COMBO HITS"), (60, str(hits).encode()),
                     (70, b"EXPERIENCE"), (70, str(tally).encode())], rows)


def award(rom, popup, success, protected):
    p, parent, actor = setup(rom, popup, 0, success + popup)
    hits = 4 if popup else 3
    tally = 19 + 2*hits
    xp = 80 if popup else 0
    p.put(TOTAL, xp)
    p.put(parent + 0x6CC, hits, 2)
    p.put(parent + 0x6C6, 19, 2)
    p.put(parent + 0x6AA, 0x502, 2)
    p.put(actor + 0x64, 0xD0C)
    if protected:
        p.cpu.mem_protect(0, 0x1000, UC_PROT_EXEC | UC_PROT_READ)
    order, writes = [], []

    def observe(cpu, pc, *_):
        if pc == EXPERIENCE:
            order.append((pc, p.reg(ARGS[1])))
        elif pc == SITE:
            order.append((pc, p.get(FREE_CONTROLLER)))
            if popup:
                require(p.get(p.get(parent) + 8) == 0x80062FF0, "prior tier popup")
        elif pc == HITS or pc == TALLY:
            order.append((pc, p.reg(UC_MIPS_REG_V0)))

    def write(cpu, access, addr, size, value, _):
        pc = p.reg(UC_MIPS_REG_PC)
        if SITE + 8 <= pc <= TALLY or phys(addr) < 0x1000:
            writes.append((pc, phys(addr), size, value))

    p.cpu.hook_add(UC_HOOK_CODE, observe)
    p.cpu.hook_add(UC_HOOK_MEM_WRITE, write, begin=phys(POOL), end=phys(POOL)+65*STRIDE-1)
    p.cpu.hook_add(UC_HOOK_MEM_WRITE, write, begin=0, end=0xFFF)
    require(p.get(SITE) == 0x0C00A0C3, "clone JAL")
    try:
        p.run(RESET, count=100000)
    except UcError as exc:
        if not protected or exc.errno != UC_ERR_WRITE_PROT:
            raise
    else:
        require(not protected, "expected synthetic write protection")
    base = POOL + 64*STRIDE if success else 0
    expected_order = [(EXPERIENCE, 2*hits), (SITE, base), (HITS, base)]
    expected_writes = [(HITS, phys(base)+0x718, 4, hits)]
    if not protected:
        expected_order.append((TALLY, base))
        expected_writes.append((TALLY, phys(base)+0x714, 4, tally))
    require(order == expected_order, order)
    require(writes == expected_writes, writes)
    require(p.get(TOTAL) == xp + 2*hits and not p.get(FREE_CONTROLLER), "award and pressure")
    if protected:
        require(p.get(parent + 0x6CC, 2) == hits and p.get(parent + 0x6C6, 2) == tally,
                "interrupted before reset")
    else:
        require(not p.get(parent + 0x6CC, 2) and not p.get(parent + 0x6C6, 2) and
                not p.get(parent + 0x6AA, 2) and p.get(actor + 0x64) == 0x10, "reset")
        require(p.get(base + 0x718) == hits and p.get(base + 0x714) == tally, "both stores")
    if success:
        require(p.get(parent) == base and p.get(base + 8) == DISPLAY, "counter process")
        display(p, base, hits, tally)


def gates(rom):
    for health, player, hits, total in ((0, 0, 4, 0), (1, 1, 4, 0),
                                       (1, 0, 1, 0), (1, 0, 4, 1425)):
        p, parent, actor = setup(rom, 0, 0, 1)
        p.put(0x802C1AC0, parent if player else 0)
        p.put(parent + 0x654, health, 2)
        p.put(parent + 0x6CC, hits, 2)
        p.put(parent + 0x6C6, 19, 2)
        p.put(0x800C2558, 7, 2)
        p.put(TOTAL, total)
        p.run(RESET, count=100000)
        require(not p.get(parent) and p.get(TOTAL) == total, "no counter process")
        require(p.get(parent + 0x6CC, 2) == (0 if health else hits), "hit reset")
        require(p.get(parent + 0x6C6, 2) == (0 if health else 19), "XP reset")
        require(p.get(0x800C2558, 2) == (0 if player else 7), "player pickup reset")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    gates(rom)
    for popup in (0, 1):
        for success, protected in ((True, False), (False, False), (False, True)):
            award(rom, popup, success, protected)
    print("Resident 80032D28: four gates, six allocation cases and two first frames passed")
