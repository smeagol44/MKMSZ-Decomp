"""Run eight more stock functions whose null record accesses the source names.

Four partner attacks and four package effects run with their pools filled,
with a writable low page and with a protected low page. The method and its
limits are those of trace_unchecked_records. Pool pressure, positions, strike
results and services are synthetic.
"""
from argparse import ArgumentParser

from unicorn import UC_HOOK_CODE

from engine_contracts import ARGS, CURRENT, FREE_ACTOR, FREE_CONTROLLER, OBJECT, PARENT, POOL, phys
from layout import read_rom, require
from traces.actors.trace_effect_ownership import ACTIVE, fixture
from traces.actors.trace_script_contracts import ADVANCE, WAIT
from traces.actors.trace_unchecked_records import (
    BODY, CHANNELS, EXIT, FREE_PALETTE, FREE_TEXTURE, INSERT, MODES, PALETTE, PAN, PLAY, REMOVE,
    SECOND, STRIKE, TEXTURE, execute, span,
)
from traces.stages.trace_prison_intro import RESOURCE, payload

SELECT, INSTALL, PHASE, REACT = 0x8002FE54, 0x80032CD4, 0x80031070, 0x8002E078
FIND, CHANCE, JUMP = 0x80028510, 0x80016008, 0x8007CB84
PLAYER = 0x802C1AC0
SERVICES = (SELECT, INSTALL, PHASE, ADVANCE, WAIT, PLAY, PAN, SECOND, 0x80032880, 0x80049F90,
            0x80064B98, 0x80064FA4, 0x80044B34, 0x8005AAE4)

# Start, end, first store, distance from the owner, height, +684 word and the
# partner entry after a miss, contact on the first test and contact on the
# second. The first attack also reads the word at 802ECD88, which the strike
# service sets to its call count here.
PARTNERS = {
    "flight": (0x800453C8, 0x800456C8, 0x8004545C, 0x5A00, 0x9000, None,
               (0x800451B0, 0x80045048, 0x80045104)),
    "detached": (0x80045A0C, 0x80045C10, 0x80045AA0, 0x5000, 0x8000, None, (0x80045774,)*3),
    "low": (0x800469B0, 0x80046C94, 0x80046A90, 0x9600, 0xC000, 0x6E00,
            (0x80046834, 0x800466C0, 0x800466C0)),
    "level": (0x80046C94, 0x80046F74, 0x80046D70, 0x2800, 0xB800, 0,
              (0x80046834, 0x800466C0, 0x800466C0)),
}


def partner(rom, name, contact, mirrored, mode):
    """One attack to its return. Without a clone the partner reads are at +4."""
    start, end, fault, dx, dy, extra, installs = PARTNERS[name]
    p = fixture(rom)
    p.put(POOL + 0x6E0, OBJECT)
    for at, value, size in ((0x2C, 0x30000, 4), (0x30, 0x20000, 4), (0x34, 0x180, 4),
                            (0x78, 27, 2), (0x8C, 0x10 if mirrored else 0, 2)):
        p.put(OBJECT + at, value, size)
    other = PARENT + 0x800
    children = []
    if mode == "filled":
        # Stand in for the first clone, which publishes a partner during the
        # wait that follows its parent link.
        p.put(OBJECT + 0x404, other)
        node = p.get(FREE_CONTROLLER)
        children = [node, p.get(node)]

        def publish(*_):
            if p.get(node + 0x680) == POOL and not published:
                published.append(p.put(POOL + 0x648, OBJECT + 0x400))

        published = []
        p.cpu.hook_add(UC_HOOK_CODE, publish, begin=WAIT, end=WAIT)
    else:
        p.put(FREE_CONTROLLER, 0)
        p.put(4, other)
    strikes, installed, loads = [], [], []
    stubs = {**dict.fromkeys(SERVICES, 0), STRIKE: 0}

    def observe(cpu, pc, *_):
        if pc == INSTALL:
            installed.append((p.reg(ARGS[0]), p.reg(ARGS[1])))
        elif pc == SELECT and p.get(CURRENT) != POOL:
            loads.append(p.get(CURRENT))
        elif pc == STRIKE:
            strikes.append(p.reg(ARGS[0]))
            p.put(0x802ECD88, len(strikes), 2)
            stubs[STRIKE] = 0x8000 if len(strikes) == contact else 0x4000

    for pc in (INSTALL, SELECT, STRIKE):
        p.cpu.hook_add(UC_HOOK_CODE, observe, begin=pc, end=pc)
    writes = span((0x680, 8 if extra is not None else 4), (0x6F4, 12))
    if execute(p, mode, (start, end), span((4, 4)), writes, fault, stubs=stubs) is None:
        return
    require(p.get(CURRENT) == POOL and loads == [other], "partner stream, then the owner again")
    entry = installs[contact]
    require(installed == [(other, entry)] and not p.get(POOL + 0x648), ("released partner", installed))
    require(len(strikes) == (0 if name == "detached" else contact or 2), "strike count")
    record = children[1] if children else 0
    want = (0x30000 + (-dx if mirrored else dx), 0x20000 - dy, 0x180)
    require(tuple(p.get(record + at) for at in (0x6F4, 0x6F8, 0x6FC)) == want, "burst position")
    first = children[0] if children else 0
    require(p.get(first + 0x680) == POOL and
            (extra is None or p.get(first + 0x684) == extra), "parent link")


def launcher(rom, mode):
    """80056420 to its exit, with stock construction and a finished owner."""
    p = fixture(rom)
    p.cpu.mem_write(phys(RESOURCE), bytes(payload(rom, "87")))
    p.put(0x80291C10, RESOURCE)
    p.put(0x802C18F4, 0)
    for at, value in ((0x6F4, 0x30000), (0x6F8, 0x20000), (0x6FC, 7)):
        p.put(POOL + at, value)
    if mode != "filled":
        p.put(FREE_ACTOR, 0)
    released = []
    for pc in (FREE_TEXTURE, FREE_PALETTE):
        p.cpu.hook_add(UC_HOOK_CODE, lambda cpu, pc, *_: released.append(p.reg(ARGS[0])),
                       begin=pc, end=pc)
    stubs = {**dict.fromkeys((INSERT, REMOVE, PHASE, FREE_TEXTURE, FREE_PALETTE), 0),
             PALETTE: 0x141, TEXTURE: 0x25}
    writes = span((0x2C, 8), (0x5C, 2), (0x64, 4), (0x8C, 2), (0x9C, 4), (0xD8, 4))
    done = execute(p, mode, (0x80056420, 0x800565B4), span((0x9C, 4)), writes, 0x800564C4,
                   end=EXIT, stubs=stubs)
    if done is not None:
        require(released == [0x25, 0x141], ("both handles released", released))


def floor(rom, kind, actor, controller, mode, start=0x20000, x=0x32200):
    """8005F6D0 on one synthetic floor with no, a held or a kind 12 fighter."""
    p = fixture(rom)
    p.cpu.mem_write(phys(RESOURCE), bytes(payload(rom, "87")))
    p.put(0x80291C10, RESOURCE)
    source, table, fighter, body = OBJECT, OBJECT + 0x400, PARENT, OBJECT + 0x200
    p.put(0x800C2568, table)
    record = table + 0xB8
    for at, value in ((0, 0x100), (4, 0x200), (12, 2)):
        p.put(record + at, value)
    p.put(record + 0x10, -0x100 & 0xFFFF, 2)
    p.put(record + 0x18, 0x400, 2)
    p.put(POOL + 0x6E0, source)
    p.put(POOL + 0x6F4, 1)
    p.put(source + 0x2C, start & 0xFFFFFFFF)
    y = 0x200*256 + 0xD800
    for at, value in ((0x64, 0), (0x2C, x + 0x4000), (0x30, y - 0xD800)):
        p.put(body + at, value)
    p.put(body + 0x78, 12 if kind == "cold" else 0, 2)
    p.put(fighter + 0x6AA, 0, 2)
    p.put(fighter + 0x6B2, 0, 2)
    p.put(fighter + 0x6E0, body)
    if mode != "filled" and not actor:
        p.put(FREE_ACTOR, 0)
    if mode != "filled" and not controller:
        p.put(FREE_CONTROLLER, 0)
    child, made = p.get(FREE_CONTROLLER), p.get(FREE_ACTOR)
    reactions, released = [], []

    def react(*_):
        reactions.append((p.reg(ARGS[0]), p.reg(ARGS[1])))
        p.put(fighter + 0x6AA, 0x624, 2)

    p.cpu.hook_add(UC_HOOK_CODE, react, begin=REACT, end=REACT)
    for pc in (FREE_TEXTURE, FREE_PALETTE):
        p.cpu.hook_add(UC_HOOK_CODE, lambda cpu, pc, *_: released.append(pc), begin=pc, end=pc)
    stubs = {**dict.fromkeys((INSERT, REMOVE, ADVANCE, WAIT, REACT, PLAY, 0x80064FA4, FREE_TEXTURE,
                              FREE_PALETTE), 0),
             PALETTE: 0x141, TEXTURE: 0x25, CHANCE: 0x8000, FIND: 0 if kind == "none" else fighter}
    reads, writes, fault = set(), set(), 0x8005F7A0
    if not actor:
        writes = span((0x2C, 8), (0x5C, 2), (0x64, 4), (0x8C, 2), (0x9C, 4), (0xD8, 4))
        reads = span((0x2C, 4), (0x8C, 2), *([] if kind == "none" else [(0x30, 4)]))
    else:
        fault = 0x8005FABC
    if not controller and kind == "cold":
        writes = writes | span((0x680, 12))
    done = execute(p, mode, (0x8005F6D0, 0x8005FB60), reads, writes, fault, end=EXIT, stubs=stubs)
    if done is None:
        require(p.get(0x802E7DE8, 2) == 1, "busy word held at the fault")
        return
    require(not p.get(0x802E7DE8, 2) and released == [FREE_TEXTURE],
            ("texture released, palette kept", released))
    require((p.get(made + 0x2C), p.get(made + 0x30)) == (x, y), "position on the floor")
    require(reactions == ([(0x8004E728, fighter)] if kind == "held" else []), "one hold")
    if kind == "held":
        require((p.get(fighter + 0x714), p.get(fighter + 0x718), p.get(fighter + 0x6F0)) ==
                (0, x, 0x8004E728), "hold record")
    if kind == "cold":
        record = child if controller or mode == "filled" else 0
        require((p.get(record + 0x680), p.get(record + 0x684), p.get(record + 0x688)) ==
                (8, POOL, -0x3C00 & 0xFFFFFFFF), "particle child")


def companion(rom, slots, mode):
    """80060A3C to its restart. Without a slot both records are zero."""
    p = fixture(rom)
    p.cpu.mem_write(phys(RESOURCE), bytes(payload(rom, "87")))
    p.put(POOL + 0x714, RESOURCE)
    p.put(POOL + 0x6E4, 0xF00)
    p.put(POOL + 0x718, (0xFC4 - 0xF00) // 4)
    p.put(PLAYER, PARENT)
    p.put(0x802E73DC, OBJECT)
    p.put(PARENT + 0x6E0, OBJECT)
    first = p.get(FREE_ACTOR)
    second = p.get(first)
    if mode != "filled":
        p.put(first if slots else FREE_ACTOR, 0)
    stubs = {PALETTE: 0x141, TEXTURE: 0x25}
    own = span((0x2C, 12), (0x5C, 2), (0x64, 4), (0x8C, 2), (0x9C, 4), (0xAC, 6), (0xD8, 4),
               (0xEC, 2)) | CHANNELS
    reads, writes, fault = set(), BODY, 0x80060C38
    if not slots:
        stubs[INSERT] = 0
        reads, writes, fault = BODY, BODY | own, 0x80060B08
    done = execute(p, mode, (0x80060A3C, 0x80060D14), reads, writes, fault, end=JUMP, stubs=stubs)
    if done is None:
        require(p.get(ACTIVE) == 0, "handles held at the fault")
        return
    copy = (second if mode == "filled" else 0) if slots or mode == "filled" else 0
    require(p.get(POOL + 0x714) == copy and p.get(POOL + 8) == 0x80060D14, "published copy")
    if slots:
        require(p.get(copy + 0x9C) == p.get(first + 0x9C) == 0x2500C1, "shared handles")


def falling(rom, side, mode):
    """80062010 to its exit with one animation pass."""
    p = fixture(rom)
    p.cpu.mem_write(phys(RESOURCE), bytes(payload(rom, "87")))
    p.put(0x8010BCF0, RESOURCE)
    p.put(0x800A1610, 2)
    for at, value in ((0x6E4, side), (0x714, 0x5000), (0x718, 0x6000), (0x6F4, 0x100)):
        p.put(POOL + at, value & 0xFFFFFFFF)
    actor = p.get(FREE_ACTOR) if mode == "filled" else 0
    if mode != "filled":
        p.put(FREE_ACTOR, 0)
    stubs = {**dict.fromkeys((INSERT, REMOVE, FREE_TEXTURE, FREE_PALETTE), 0), ADVANCE: 2,
             PALETTE: 0x141, TEXTURE: 0x25}
    writes = span((0x14, 8), (0x2C, 12), (0x5C, 2), (0x64, 4), (0x8C, 2), (0x9C, 4), (0xD8, 4))
    reads = set() if side == 0x8000 else span((0x8C, 2))
    done = execute(p, mode, (0x80062010, 0x80062294), reads, writes, 0x800620E0, end=EXIT,
                   stubs=stubs)
    if done is None:
        require(p.get(0x800A1610) == 3, "count held at the fault")
        return
    speed = {0x8000: -0x40000, 0x4000: 0x40000}.get(side, side)
    require(p.get(actor + 0x14) == speed & 0xFFFFFFFF and p.get(0x800A1610) == 2 and
            p.get(actor + 0x8C, 2) == (0x1040 if side in (0x8000, -5) else 0x1050), "direction")


def cases(rom, mode):
    for name in PARTNERS:
        for contact, mirrored in ((0, False), (1, True), (2, False)):
            yield partner(rom, name, contact, mirrored, mode)
    yield launcher(rom, mode)
    for kind in ("none", "held", "cold"):
        yield floor(rom, kind, False, False, mode)
    # Beyond either end the actor moves inside by 0x4800.
    yield floor(rom, "none", False, False, mode, -0x40000, 0x4800)
    yield floor(rom, "none", False, False, mode, 0x60000, 0x4B800)
    yield floor(rom, "cold", True, False, mode)
    for slots in (0, 1):
        yield companion(rom, slots, mode)
    for side in (0x8000, 0x4000, -5, 5):
        yield falling(rom, side, mode)


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    image = read_rom(parser.parse_args().rom)
    total = sum(1 for state in MODES for _ in cases(image, state))
    print(f"Eight functions, {total} filled, writable and protected record cases passed")
