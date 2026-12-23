"""Run seven stock functions whose null record accesses the C source spells out.

Each case forces one empty pool and runs with the pool filled, with a writable
low page and with a protected low page. The complete set of low bytes touched
from inside the function is compared with the fields named in the source.
Pool pressure, positions and services are synthetic. Neither a shortage nor
the low page mapping is claimed for play. The callees that receive a zero
record are modeled where noted, so their own accesses are outside this probe.
"""
from argparse import ArgumentParser

from unicorn import UC_ERR_WRITE_PROT, UC_HOOK_CODE, UC_PROT_EXEC, UcError
from unicorn.mips_const import UC_MIPS_REG_0, UC_MIPS_REG_PC, UC_MIPS_REG_S6, UC_MIPS_REG_S7

from engine_contracts import ARGS, CURRENT, FREE_ACTOR, FREE_CONTROLLER, OBJECT, PARENT, POOL, phys
from layout import read_rom, require
from traces.actors.trace_effect_ownership import ACTIVE, fixture
from traces.actors.trace_script_contracts import ADVANCE, LIST, SCRIPT, WAIT, setup
from traces.stages.trace_prison_intro import RESOURCE, payload, word
from traces.stages.trace_rope_contact import TABLE, WORK, geometry

PALETTE, TEXTURE, FREE_PALETTE, FREE_TEXTURE = 0x8001C528, 0x8001C2B4, 0x8001C64C, 0x8001C424
INSERT, REMOVE, EXIT = 0x80024650, 0x80024B00, 0x80028564
AIRBORNE, PLAY, PAN, SECOND, STRIKE = 0x800321D0, 0x80064C18, 0x80065200, 0x80030378, 0x8002BA04
# Link store of the stock insertion with an empty active list.
INSERTED = 0x800246C0
MODES = ("filled", "writable", "protected")


def span(*fields):
    """Offset, size pairs as a set of bytes."""
    return {b for at, size in fields for b in range(at, at + size)}


LOADS = {0x20: 1, 0x21: 2, 0x23: 4, 0x24: 1, 0x25: 2, 0x37: 8}
STORES = {0x28: 1, 0x29: 2, 0x2B: 4, 0x3F: 8}
PARTIAL = {0x22, 0x26, 0x2A, 0x2E}      # lwl, lwr, swl and swr, for unaligned copies only


class Low:
    """Decode the first page accesses made by one function's own code.

    Memory hooks on delay-slot stores disturb Unicorn's branch state, so the
    address comes from the instruction word and the base register instead.
    """
    def __init__(self, p, start, end):
        self.reads, self.writes, self.sites = set(), set(), []

        def step(cpu, pc, *_):
            ins = p.get(pc)
            op = ins >> 26
            size = LOADS.get(op) or STORES.get(op)
            require(size or op in PARTIAL or not 0x20 <= op < 0x40, ("unmodeled access", hex(pc)))
            if size or op in PARTIAL:
                offset = (ins & 0xFFFF) - ((ins & 0x8000) << 1)
                address = phys(p.reg(UC_MIPS_REG_0 + ((ins >> 21) & 31)) + offset)
                if address < 0x1000:
                    require(size, ("unaligned access to a zero record", hex(pc)))
                    self.sites.append(pc)
                    target = self.reads if op in LOADS else self.writes
                    target.update(range(address, address + size))

        p.cpu.hook_add(UC_HOOK_CODE, step, begin=start, end=end - 4)


def execute(p, mode, extent, reads, writes, fault, kind=UC_ERR_WRITE_PROT, **call):
    """Compare one run with the expected low bytes or the first fault."""
    low = Low(p, *extent)
    if mode == "protected":
        p.cpu.mem_protect(0, 0x1000, UC_PROT_EXEC)
    try:
        result = p.run(extent[0], count=400000, **call)[0]
    except UcError as error:
        # The fault comes from the first access. A store in a delay slot
        # is reported at the branch target, so compare the decoded site.
        require(mode == "protected" and error.errno == kind,
                ("fault", mode, error, hex(p.reg(UC_MIPS_REG_PC))))
        if low.sites:
            require(low.sites == [fault], ("faulting store", list(map(hex, low.sites))))
        else:
            require(p.reg(UC_MIPS_REG_PC) == fault, "fault in the callee")
        return None
    require(mode != "protected", "missing fault")
    if mode == "filled":
        reads = writes = set()
    require((low.reads, low.writes) == (reads, writes),
            ("low bytes", mode, sorted(low.reads ^ reads), sorted(low.writes ^ writes)))
    require(mode == "filled" or fault in low.sites[:1] or fault == INSERTED,
            ("first access", list(map(hex, low.sites[:4]))))
    return result


# Copied words +4 through +117, then the mirrored render flags.
BODY = span((4, 0x114))
CHANNELS = span((0xA0, 12))


def animation(rom, token, mode):
    """Commands 11 and 16, complete, with the stock list insertion and binds."""
    bank = payload(rom, "87")
    pos = 0xDB8 if token == 11 else word(bank, 41 * 4)
    require(word(bank, pos) == token, "stock script entry")
    p = setup(rom, bank)
    p.put(PARENT + 0x6E4, RESOURCE + pos)
    if token == 11:
        # One command, then a terminator. The stock stream continues.
        for i, value in enumerate((11, word(bank, pos + 4), 0)):
            p.put(SCRIPT + 4 * i, value)
        p.put(PARENT + 0x6E4, SCRIPT)
    child = 0x80304000
    p.put(FREE_ACTOR, child if mode == "filled" else 0)
    placed = ((0x2C, 12), (0x5C, 2), (0x64, 4), (0x7C, 4), (0x8C, 2), (0x98, 4), (0x9C, 4),
              (0xD8, 4))
    if token == 11:
        writes = span((4, 4), (0x78, 2), (0xAC, 6), *placed) | CHANNELS
        reads = span((0x8C, 2))
        fault = 0x800309A0
    else:
        writes = span((0x34, 4), *((a, n) for a, n in placed if a != 0x2C), (0xEC, 2),
                      (0xFC, 6)) | CHANNELS
        reads = span((0x64, 4), (0x8C, 2), (0x98, 4))
        fault = 0x80030BB0
    result = execute(p, mode, (ADVANCE, 0x80030E98), reads, writes, fault, args=(OBJECT,),
                     stubs={PALETTE: 0x141})
    if result is None:
        require(not p.get(LIST), "nothing inserted before the fault")
        return
    require(result == (0x4002 if token == 11 else 0x4001), "command result")
    link = p.get(PARENT + (0x714 if token == 11 else 0x650))
    require(link == p.get(LIST) == (child if mode == "filled" else 0), "published record")
    require(p.get(link + 0x9E, 2) == (0xC1 if token == 11 else p.get(OBJECT + 0x9E, 2)), "palette")


def debris(rom, base, kind, mode):
    """8005E1FC with a missing package actor and modeled motion services."""
    p = fixture(rom)
    p.put({"generic": 0x80111000, "second": 0x802E7268, "third": 0x802E83E4,
           "first": 0x801AE46C}[base], RESOURCE)
    for at, value in ((0x684, RESOURCE), (0x680, 0x4300), (0x688, 0), (0x68C, 0),
                      (0x690, kind), (0x714, 0x5000), (0x718, 0x6000)):
        p.put(POOL + at, value)
    if mode != "filled":
        p.put(FREE_ACTOR, 0)
    p.reg(UC_MIPS_REG_S6, 0x123456)
    rises, sounds = [], []

    def motion(cpu, pc, *_):
        (rises if pc == AIRBORNE else sounds).append(p.reg(ARGS[2 if pc == AIRBORNE else 0]))

    for pc in (AIRBORNE, PLAY):
        p.cpu.hook_add(UC_HOOK_CODE, motion, begin=pc, end=pc)
    stubs = dict.fromkeys((AIRBORNE, PLAY, PAN, SECOND, REMOVE, FREE_TEXTURE, FREE_PALETTE, ADVANCE,
                           INSERT), 0)
    stubs.update({PALETTE: 0x141, TEXTURE: 0x25, 0x80015F80: 0x1000, 0x80015FD8: 0})
    writes = span((0x2C, 8), (0x64, 4), (0x8C, 2), (0x9C, 4), (0xD8, 4))
    reads = span((0x2C, 4))
    done = execute(p, mode, (0x8005E1FC, 0x8005E530), reads, writes,
                   0x8005E2A0, end=EXIT, stubs=stubs)
    if done is None:
        require(p.get(CURRENT) == POOL and not p.get(ACTIVE) and not p.get(POOL + 0x6E0),
                "handles still held at the fault")
        return
    # Mode 1 never assigns the vertical speed. The second bounce halves
    # whatever the caller left in s6.
    rise = 0 if kind else -0x81000 & 0xFFFFFFFF
    second = 0x123456 >> 1 if kind else -0x40800 & 0xFFFFFFFF
    require(rises == [rise, second], ("bounce speeds", rises))
    require(sounds == {"first": [0x31, 0x22A], "second": [0x113], "third": [0x205],
                       "generic": [0x22A]}[base], ("package sounds", sounds))


def mirrored(rom, slots, mode):
    """8005FB60 through its first wait. Without a slot both records are zero."""
    p = fixture(rom)
    p.cpu.mem_write(phys(RESOURCE), bytes(payload(rom, "87")))
    p.put(0x80291C10, RESOURCE)
    p.put(0x800A1610, 2)
    p.put(POOL + 0x6E4, 0x8000)
    first = p.get(FREE_ACTOR)
    second = p.get(first)
    if mode != "filled":
        p.put(first if slots else FREE_ACTOR, 0)
    stubs = {PALETTE: 0x141, TEXTURE: 0x25}
    own = span((0x14, 4), (0x18, 4), (0x2C, 12), (0x5C, 2), (0x64, 4), (0x8C, 2), (0x9C, 4),
               (0xD8, 4))
    reads, writes = span((0x8C, 2)), BODY
    fault = 0x8005FD7C
    if not slots:
        # The copy reads and writes the same zero record. The stock
        # insertion and animation of a zero actor are modeled.
        stubs.update({INSERT: 0, ADVANCE: 1})
        reads, writes = BODY, BODY | own
        fault = 0x8005FC6C
    done = execute(p, mode, (0x8005FB60, 0x8005FEBC), reads, writes, fault, end=WAIT, stubs=stubs)
    if done is None:
        require(p.get(0x800A1610) == 3 and p.get(ACTIVE) == (first if slots else 0),
                "count and handles held at the fault")
        return
    require(p.reg(ARGS[0]) == 2 and p.get(0x800A1610) == 3, "two-tick refresh")
    if slots:
        copy = second if mode == "filled" else 0
        require(p.get(copy + 0x8C, 2) == p.get(first + 0x8C, 2) ^ 0x10 and
                p.get(copy + 0x2C) == p.get(first + 0x2C) and
                p.get(copy + 0x9C, 2) == 0x25, "mirrored copy")
        # Equal draw order puts the copy last. A zero record ends the list.
        require((p.get(ACTIVE), p.get(first), p.get(copy)) == (first, copy, 0), "list order")


def rope(rom, mode):
    """80036964 before its first wait, with the stock insertion."""
    p = fixture(rom, scope="overlay_earth")
    record = bytes(next(geometry(rom, ["35"]))[0])
    p.put(0x80111FF0, TABLE)
    for at in (TABLE, WORK):
        p.cpu.mem_write(phys(at), record)
    p.put(POOL + 0x714, 0)
    p.put(POOL + 0x718, WORK)
    p.reg(UC_MIPS_REG_S7, 0x123456)
    if mode != "filled":
        p.put(FREE_ACTOR, 0)
    writes = span((8, 2), (0x68, 10), (0x80, 2), (0x98, 4), (0x9E, 2)) | CHANNELS
    done = execute(p, mode, (0x80036964, 0x80037848), set(), writes,
                   INSERTED, end=0x80036B5C)
    if done is not None:
        require(p.get(p.get(ACTIVE) + 0x98) == WORK, "drawn working record")


def partner(rom, thrown, hits, mode):
    """The two partner sequences to their ends. Without a clone every later
    partner read is at +4. The word there stands in for a controller."""
    p = fixture(rom)
    p.put(POOL + 0x6E0, OBJECT)
    p.put(OBJECT + 0x78, 29 if thrown else 27, 2)
    p.put(OBJECT + 0x98, RESOURCE)
    p.put(0x802C1AC0, PARENT)
    p.put(PARENT + 0x6E0, OBJECT + 0x200)
    p.put(0x8009A910, 9)
    if mode == "filled":
        # Stand in for the clone, which publishes a partner during each wait.
        p.put(OBJECT + 0x404, PARENT + 0x800)
        p.cpu.hook_add(UC_HOOK_CODE, lambda *_: p.put(POOL + 0x648, OBJECT + 0x400),
                       begin=WAIT, end=WAIT)
    else:
        p.put(FREE_CONTROLLER, 0)
        p.put(4, PARENT + 0x800)
    services = (0x8002B1C0, 0x80032880, 0x8002FE54, ADVANCE, WAIT, PLAY, PAN, 0x80064FA4,
                0x80044B34, 0x80030378, 0x800303D8, 0x80031070, 0x80031EF0, 0x80034C8C,
                0x80032CD4, 0x80034578)
    stubs = {**dict.fromkeys(services, 0), 0x80015F80: 777, STRIKE: 0x8000 if hits else 0x4000,
             PALETTE: 0x141}
    loads, installs = [], []

    def observe(cpu, pc, *_):
        if pc == 0x80032CD4:
            installs.append((p.reg(ARGS[0]), p.reg(ARGS[1])))
        elif p.get(CURRENT) != POOL:
            loads.append((pc, p.get(CURRENT)))

    for pc in (0x8002FE54, ADVANCE, 0x80030378, 0x80032CD4):
        p.cpu.hook_add(UC_HOOK_CODE, observe, begin=pc, end=pc)
    extent, fault, writes = (
        ((0x80047E10, 0x8004817C), 0x80047F64, span((0x680, 12))) if thrown else
        ((0x80044CB4, 0x80044F8C), 0x80044D44, span((0x680, 4))))
    done = execute(p, mode, extent, span((4, 4)), writes, fault, stubs=stubs)
    if done is None:
        return
    other = PARENT + 0x800
    require(p.get(CURRENT) == POOL, "restored controller")
    if thrown:
        # The random choice skips the last of three phases.
        require(installs == [(other, 0x80047BC8 if hits else 0x80047D20)] * 2 and
                loads == [(0x8002FE54, other)] * 2, ("thrown partner", installs, loads))
    else:
        require(not installs and loads == [(0x8002FE54, other), (0x80030378, other),
                                           *[(ADVANCE, other)] * 3], ("palette partner", loads))


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    image = read_rom(parser.parse_args().rom)
    for state in MODES:
        for command in (11, 16):
            animation(image, command, state)
        for package in ("generic", "first", "second", "third"):
            for flag in (0, 1):
                debris(image, package, flag, state)
        for spare in (0, 1):
            mirrored(image, spare, state)
        rope(image, state)
        for call in ((True, True), (True, False), (False, False)):
            partner(image, *call, state)
    print("Seven functions, 48 filled, writable and protected record cases passed")
