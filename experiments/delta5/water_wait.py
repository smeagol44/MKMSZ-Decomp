"""Bounded Water startup evidence only. No scheduler, game or interrupts simulated.

Preserved by Delta V from PR #118 (experiments/omega7-water/check.py at f2269631).
See README.md. Changes no manifest and earns no coverage.
"""
import argparse

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_V1

from engine_contracts import CURRENT, Probe, PARENT, SENTINEL
from layout import read_rom, require


def check_inputs(rom, mode):
    p = Probe(rom)
    p.put(0x802ECE18, mode, 2)
    p.put(0x802ECE2C, 0, 2)
    # Allow either player's dispatch if the mode test alone lets it through.
    p.put(0x802C100A, 1, 2)
    p.put(0x801AF410, 1, 2)
    p.put(CURRENT, PARENT)
    seen = set()
    p.cpu.hook_add(UC_HOOK_CODE, lambda uc, pc, size, data: seen.add(pc))
    entries = set()
    for i in range(64):
        entry = p.get(0x8009A9D8 + i * 8)
        if entry:
            p.run(entry, end=0x80028564, count=256)
            entries.add(entry)
    require(not seen.intersection((0x8002830C, 0x80028794, 0x80015864)), "dispatched")
    require(p.get(0x802ECE18, 2) == mode and p.get(0x802ECE2C, 2) == 0, "mode changed")
    return len(entries)


def remaining(p, extra, initial):
    p.put(SENTINEL, PARENT)
    p.reg(UC_MIPS_REG_V1, SENTINEL)
    p.put(PARENT + 0x6DA, initial, 2)
    p.put(0x802ECD44, extra, 2)
    # Stop immediately before the branch on the signed updated halfword.
    p.run(0x80028664, end=0x8002868C)
    ticks = p.get(PARENT + 0x6DA, 2)
    return (ticks ^ 0x8000) - 0x8000


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    for mode in (6, 0x1A):
        print(f"mode {mode:#x}: {check_inputs(rom, mode)} distinct callbacks reached removal")
    probe = Probe(rom)
    for extra in (0, 0x8000, 0x8001):
        waits = tuple(remaining(probe, extra, n) for n in (1, 64))
        print(f"extra {extra:#x}: (input, loader) waits {waits}")
        require((waits[0] > 0) == (extra == 0x8001), "input dispatch mismatch")
        require((waits[1] > 0) == (extra == 0), "loader dispatch mismatch")
