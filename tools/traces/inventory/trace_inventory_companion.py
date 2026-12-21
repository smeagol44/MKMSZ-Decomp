"""Compare the two bounded inventory schedules with one real waiting mirror job."""
import argparse

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_PC

from engine_contracts import CURRENT, FREE_ACTOR, FREE_CONTROLLER, POOL, RETURN, SENTINEL
from layout import read_rom, require
from traces.actors.trace_effect_ownership import ACTIVE, BUSY, PAL_ACTIVE, REFS
from traces.inventory.trace_inventory_isolation import DISPATCH, FRONTEND, SAVED_NEXT, chain, exercise
from traces.actors.trace_model_companions import BANK, MIRROR, PRIMARY, SOURCE, ice_fixture
from traces.stages.trace_prison_intro import payload


def check(rom, late):
    p = ice_fixture(rom, bytes(payload(rom, "87")))
    p.put(CURRENT, SENTINEL)
    releases = []

    def record(cpu, pc, *_):
        releases.append(p.get(CURRENT))

    p.cpu.hook_add(UC_HOOK_CODE, record, begin=0x8001C424, end=0x8001C424)
    exercise(rom, late, participant=p)
    stream = BANK + p.get(BANK + 0xFA0)
    require(p.get(POOL + 8) == 0x800287B8 and p.get(POOL + 0x6DA, 2) == 2 and
            p.get(POOL + 0x6E4) == stream + (12 if late else 16), "paused cursor")
    require((p.get(POOL + 0x6E0), p.get(POOL + 0x714)) == (PRIMARY, MIRROR),
            "retained primary and companion")
    require(p.get(REFS, 2) == 1 and p.get(BUSY, 2) == 1 and
            p.get(PAL_ACTIVE, 2) == 0xC0 and not releases, "outstanding resources")

    if not late:
        require(p.get(ACTIVE) == MIRROR and POOL in chain(p, SENTINEL), "rejoined effect")
        for _ in range(8):
            p.run(DISPATCH, count=200000)
        require(p.get(ACTIVE) == SOURCE and POOL in chain(p, FREE_CONTROLLER) and
                releases == [POOL] and not p.get(BUSY, 2), "normal deferred release")
        return

    saved = chain(p, SAVED_NEXT)
    require(POOL in saved and not p.get(ACTIVE) and p.get(FREE_ACTOR) == SOURCE and
            p.get(SOURCE) == PRIMARY and p.get(PRIMARY) == MIRROR, "actor reset before title")
    # Continue on the paused guest stack. Supply only presentation and text.
    # Stop on the call to reset_frontend_state, before new asset loading.
    stops = []

    def stop(cpu, pc, *_):
        stops.append(pc)
        p.reg(UC_MIPS_REG_PC, RETURN)

    p.cpu.hook_add(UC_HOOK_CODE, stop, begin=0x80014308, end=0x80014308)
    display = {0x8001CA68: 0, 0x8001D1BC: 0}
    p.run(FRONTEND, stubs=display, count=200000)
    for i in range(4):
        p.run(DISPATCH, stubs=display, count=200000)
        require(bool(p.get(BUSY, 2)) == (i < 3), "title image slot reset timing")
    require(stops == [0x80014308] and p.get(PAL_ACTIVE, 2) == 0xFFFF and
            p.get(REFS, 2) == 1 and not releases and chain(p, SAVED_NEXT) == saved,
            "slot reset without owner release or controller recovery")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    for late in (False, True):
        check(rom, late)
    print("Mirror job rejoined and released normally, or stranded through the first title slot reset")
