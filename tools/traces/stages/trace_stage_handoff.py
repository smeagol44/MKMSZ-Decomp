"""Stock dispatcher through completion, optional fade and entry to the next loader."""
import argparse

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_PC

from engine_contracts import (ARGS, CONTROLLER_COUNT, CURRENT, OBJECT, PARENT,
                              POOL, RETURN, Probe)
from layout import read_rom, require
from traces.stages.trace_earth_successor import CLONE, WAIT
from traces.actors.trace_effect_ownership import ACTIVE, BUSY, DISPATCH, PAL_ACTIVE, REFS, fixture
from traces.stages.trace_stage_actor_holds import EXIT, WATCHER, place_player

SET, DIM, RAISE = 0x800615D8, 0x800615FC, 0x80061678
DARKEN_PANEL, LIGHT_PANEL = 0x80024138, 0x800241B4
TABLE, STAGE, SELECTOR = 0x800C1F80, 0x8009A910, 0x802C18F8
TRANSITION, REBUILD = 0x80035FC0, 0x80016080
# Input, control reset, audio, and display are out of scope.
STUBS = dict.fromkeys((0x80001F0C, 0x8000D080, 0x8007F548, 0x80064AF4,
                       0x80064AC4, 0x80017F78), 0)


def brightness(rom):
    p = Probe(rom)
    for entry, initial, expected in ((DARKEN_PANEL, 16, 8), (DIM, 16, 8),
                                     (LIGHT_PANEL, 16, 24), (RAISE, 16, 8)):
        p.put(TABLE - 2, 0xFFFF, 2)
        p.put(TABLE + 577*2, 0xFFFF, 2)
        p.run(SET, args=(initial,))
        p.run(entry, WAIT, count=50000)
        require(p.reg(ARGS[0]) == 2 and all(p.get(TABLE + 2*i, 2) == expected
                for i in range(577)) and p.get(TABLE - 2, 2) == 0xFFFF and
                p.get(TABLE + 577*2, 2) == 0xFFFF, "one complete brightness pass")
    for entry, initial, edge, first in ((DARKEN_PANEL, 1, 0, 65529), (DIM, 8, 0, 0),
                                        (LIGHT_PANEL, 127, 128, 135)):
        p.run(SET, args=(initial,))
        p.put(TABLE + 2, edge, 2)
        p.run(entry, EXIT)
        require([p.get(TABLE + i, 2) for i in (0, 2, 4)] == [first, edge, initial],
                "early exit leaves the suffix unchanged")


def handoff(rom, stage, target, loader, fade, temple=False):
    if temple:
        p = fixture(rom, True)
        place_player(p, rom)
        p.put(POOL + 8, WATCHER)
        p.put(POOL + 0x6DA, 1, 2)
        p.put(PARENT + 0x6AA, 0x308, 2)
    else:
        p = Probe(rom)
        p.run(0x80028280)
        # These would be invalid entries. Transition must remove both.
        p.run(CLONE, args=(0x12, RETURN))
        p.run(CLONE, args=(0x42, RETURN))
        node = p.run(CLONE, args=(0x15, TRANSITION))[0]
        p.put(node + 0x6F4, fade)
        p.put(0x802E73DC, OBJECT)
        p.put(0x802C1AC0, PARENT)
    p.put(STAGE, stage)
    p.put(0x802E72C8, 1)
    p.put(SELECTOR, 5, 2)
    p.put(0x8009AFF6, 0, 2)
    p.put(0x800A600C, 13)
    p.put(0x800A6010, 2)
    p.run(SET, args=(16,))
    visits, launches = [], []

    def trace(cpu, pc, *_):
        if pc == CLONE:
            launches.append((p.reg(ARGS[0]), p.reg(ARGS[1])))
        if pc in (TRANSITION, DIM, REBUILD, loader):
            visits.append(pc)
        if pc == REBUILD:
            require(p.get(CONTROLLER_COUNT, 2) == 1 and not p.get(0x802E73DC)
                    and not p.get(0x802C1AC0) and not p.get(SELECTOR, 2)
                    and not p.get(0x802E72C8), "only current and no live player")
            require(p.get(STAGE) == p.get(0x800C11E0) == (-target & 0xFFFFFFFF)
                    and p.get(0x800A600C) == 0xFFFFFFFF and p.get(0x800A6010) == 2,
                    "mapped sign and stock inventory filtering")
            if temple:
                require(p.get(ACTIVE) and p.get(REFS, 2) == 1 and
                        p.get(p.get(CURRENT) + 0x6E0) == p.get(ACTIVE),
                        "transition inherited the listed Temple actor")
        if pc == loader:
            p.reg(UC_MIPS_REG_PC, RETURN)  # stop before running the loader

    p.cpu.hook_add(UC_HOOK_CODE, trace)
    for _ in range(64):
        p.run(DISPATCH, stubs=STUBS, count=200000)
        if visits and visits[-1] == loader:
            break
    require(visits == [TRANSITION] + [DIM]*fade + [REBUILD, loader] and
            launches == [(0x15, TRANSITION)]*temple + [(0x101, DIM)]*fade + [(0x15, loader)]
            and p.get(STAGE) == target and p.get(CONTROLLER_COUNT, 2) == 1 and
            p.get(TABLE, 2) == (0 if fade else 16), "next loader entry")
    if temple:
        require(p.get(ACTIVE) and not p.get(REFS, 2) and not p.get(REFS - 4)
                and p.get(BUSY, 2) == 1 and p.get(PAL_ACTIVE, 2) == 0xC0,
                "dispatcher clears the cache but does not free the actor or slots")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    brightness(rom)
    handoff(rom, 0, 1, 0x8000F004, False, temple=True)
    for stage, target, loader in (
        (1, 3, 0x8000E800), (3, 2, 0x8000F7D0), (2, 5, 0x800108FC),
        (5, 4, 0x8000FF28), (4, 8, 0x80011780), (8, 9, 0x8001205C),
        (9, 11, 0x8000E06C),
    ):
        handoff(rom, stage, target, loader, True)
    print("Stage handoff: seven brightness checks and eight scheduled routes passed")
