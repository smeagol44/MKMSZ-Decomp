"""Run five more stock functions whose null record accesses the source names.

Earth and Temple overlay code and the player trail, under a forced empty
actor pool. The harness and its limits are those of unchecked_records.
Services, waits and animation are modeled. Zero handles read from the low
page name slot 0 and palette 128, never the handles that were acquired.
"""
from argparse import ArgumentParser

from unicorn import UC_ERR_READ_PROT, UC_ERR_WRITE_PROT, UC_HOOK_CODE

from engine_contracts import ARGS, CURRENT, FREE_ACTOR, OBJECT, PARENT, POOL, phys
from layout import read_rom, require
from traces.actors.trace_effect_ownership import ACTIVE, fixture
from traces.actors.trace_script_contracts import ADVANCE, WAIT
from traces.actors.trace_unchecked_records import (
    CHANNELS, EXIT, FREE_PALETTE, FREE_TEXTURE, INSERT, MODES, PALETTE, PLAY, REMOVE, STRIKE,
    TEXTURE, execute, span,
)
from traces.stages.trace_prison_intro import RESOURCE, payload

PLAYER, PLAYER_ACTOR, PICKUPS = 0x802C1AC0, 0x802E73DC, 0x802E82B8
RATE, STEP, PAN_WORLD, PHASE = 0x80031724, 0x8003174C, 0x800650EC, 0x80031070
PLACED = span((0x2C, 8), (0x5C, 2), (0x64, 4), (0x8C, 2), (0x9C, 4), (0xD8, 4))
HANDLES = span((0x9C, 4))


def calls(p, *watched):
    seen = []
    for pc in watched:
        p.cpu.hook_add(UC_HOOK_CODE, lambda cpu, at, *_: seen.append((at, p.reg(ARGS[0]))),
                       begin=pc, end=pc)
    return seen


def begin(rom, scope, file_id, slot, mode):
    p = fixture(rom, scope=scope)
    p.cpu.mem_write(phys(RESOURCE), bytes(payload(rom, file_id)))
    p.put(slot, RESOURCE)
    p.put(PLAYER, PARENT)
    p.put(PLAYER_ACTOR, OBJECT + 0x200)
    p.put(PARENT + 0x6E0, OBJECT + 0x200)
    p.put(POOL + 0x6E0, OBJECT)
    if mode != "filled":
        p.put(FREE_ACTOR, 0)
    return p


def monk(rom, entry, end, mode):
    """The exits read both handles through the actor the selector left."""
    p = begin(rom, "overlay_earth", "24", 0x802E72C4, mode)
    p.put(POOL + 0x710, PARENT)
    released = calls(p, FREE_TEXTURE, FREE_PALETTE)
    stubs = dict.fromkeys((WAIT, PLAY, 0x80064FA4, STRIKE, RATE, STEP, FREE_TEXTURE, FREE_PALETTE,
                           0x80028488, 0x8002830C), 0)
    stubs.update({PALETTE: 0x141, TEXTURE: 0x25})
    fault = 0x802ED2FC if entry == 0x802ED05C else 0x802ED73C
    done = execute(p, mode, (entry, end), HANDLES, set(), fault, UC_ERR_READ_PROT, end=EXIT,
                   stubs=stubs)
    if done is None:
        require(not released, "both handles still held at the fault")
        return
    held = mode == "filled"
    require(released == [(FREE_TEXTURE, 0x25 if held else 0), (FREE_PALETTE, 0x141 if held else 128)],
            ("released handles", released))
    require(not p.get(ACTIVE), "nothing left in the active list")


def lift(rom, mode):
    """The boss-lift owner with the defeat flag set and the lift at its floor."""
    p = begin(rom, "overlay_earth", "30", PICKUPS, mode)
    for at, base in ((0x80111FF8, 0x80340000), (0x800C2568, 0x80350000), (0x802E729C, 0x80358000)):
        p.put(at, base)
    p.put(0x802F5520, 1, 1)
    p.put(0x802F5E28, 0)
    released = calls(p, FREE_TEXTURE, FREE_PALETTE, REMOVE)
    stubs = dict.fromkeys((INSERT, ADVANCE, PHASE, PLAY, PAN_WORLD, 0x8002830C, REMOVE,
                           FREE_TEXTURE, FREE_PALETTE, 0x80028408), 0)
    stubs.update({0x8001C81C: 0x141, TEXTURE: 0x25})
    done = execute(p, mode, (0x802EF3F0, 0x802EFBE4), HANDLES, PLACED, 0x802EF4D8,
                   UC_ERR_WRITE_PROT, end=EXIT, stubs=stubs)
    if done is None:
        require(p.get(CURRENT) == POOL and not p.get(ACTIVE), "nothing inserted")
        return
    # The writable low page keeps the handles that were stored through zero.
    actor = p.get(POOL + 0x6E0)
    require(bool(actor) == (mode == "filled") and
            released == [(REMOVE, actor), (FREE_TEXTURE, 0x25), (FREE_PALETTE, 0x141)],
            ("released handles", released))


def slot6(rom, mode):
    """Temple's constructor returns the zero record after using it."""
    p = begin(rom, "overlay_temple", "30", PICKUPS, mode)
    stubs = {PALETTE: 0x141, TEXTURE: 0x25, INSERT: 0, ADVANCE: 0}
    result = execute(p, mode, (0x802EF6DC, 0x802EF890), set(), PLACED | CHANNELS, 0x802EF768,
                     UC_ERR_WRITE_PROT, stubs=stubs)
    if result is None:
        return
    require(bool(result) == (mode == "filled") and result == p.get(POOL + 0x6E0), "result")
    require(p.get(result + 0x9C, 2) == 0x25 and p.get(result + 0xA0, 12) ==
            int.from_bytes(b"\x40" * 12, "big"), "dimmed actor")


def trail(rom, mode):
    """Eight copies in one ring pass. A zero copy is requested again."""
    p = begin(rom, "global", "30", PICKUPS, mode)
    p.put(PLAYER_ACTOR, OBJECT + 0x200)
    p.put(OBJECT + 0x264, 0x12, 4)
    p.put(POOL + 0x6F4, 1)
    seen = calls(p, INSERT, REMOVE, WAIT)
    # The copy covers the whole record, then its own fields are updated.
    # The source member order leaves the link and flags readable again.
    done = execute(p, mode, (0x8005A198, 0x8005A3DC), span((0x64, 4), (0x8C, 2)), span((0, 0x118)),
                   0x8005A224, UC_ERR_WRITE_PROT, end=EXIT, stubs={WAIT: 0, INSERT: 0, REMOVE: 0})
    if done is None:
        return
    counts = [sum(pc == at for pc, _ in seen) for at in (INSERT, REMOVE, WAIT)]
    require(counts == ([8, 8, 8] if mode == "filled" else [8, 0, 8]), ("ring pass", counts))


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    image = read_rom(parser.parse_args().rom)
    for state in MODES:
        monk(image, 0x802ED05C, 0x802ED364, state)
        monk(image, 0x802ED364, 0x802ED7A4, state)
        lift(image, state)
        slot6(image, state)
        trail(image, state)
    print("Earth monk effects, boss lift, Temple slot 6 and player trail: 15 record cases passed")
