"""Run the boss dust line and Polar Blast with and without free records.

Both functions store through a pointer they do not test. The method and its
limits are those of trace_unchecked_records: pool pressure, positions, input
and services are synthetic, and neither a shortage nor the low page mapping is
claimed for play. The dust runs use a modeled effect constructor. Polar Blast
runs with the stock allocator and actor constructor.
"""
from argparse import ArgumentParser

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_S1, UC_MIPS_REG_S4, UC_MIPS_REG_S6

from engine_contracts import ARGS, CURRENT, FREE_ACTOR, OBJECT, PARENT, POOL, STACK, phys
from layout import read_rom, require
from traces.actors.trace_effect_ownership import fixture
from traces.actors.trace_script_contracts import ADVANCE, WAIT
from traces.actors.trace_unchecked_records import (
    EXIT, FREE_TEXTURE, INSERT, MODES, PALETTE, REMOVE, TEXTURE, execute, span,
)
from traces.stages.trace_prison_intro import RESOURCE, payload

DUST = 0x8006BE3C, 0x8006C0C4
BLAST = 0x8004BD28, 0x8004C920
CREATE, RANDOM, SWAP = 0x8005EF5C, 0x80015F80, 0x800287C8
BOSS, PLAYER, PLAYER_ACTOR = 0x802C1900, 0x802C1AC0, 0x802E73DC
BEGIN, SELECT, PAN, PLAY, STOP = 0x80032880, 0x8002FE54, 0x80064FA4, 0x80064C18, 0x80064D78
ROTATE, CLONE, FIND, LEAVE, REACT = 0x80070D88, 0x8002830C, 0x80028510, 0x800328FC, 0x8002E078
BUTTONS, FLASH, LAUNCH, FREEZE = 0x800BF2EE, 0x80062E08, 0x800507D0, 0x80055800
FROZEN = 0x610
INSTALL, STRONG_HIT, PENDING = 0x80032CD4, 0x8006CD24, 0x802F1330


def watch(p, stubs, handlers):
    """Call handler(p) at an entry. A result replaces the service's return."""
    def visit(cpu, pc, *_):
        result = handlers[pc](p)
        if result is not None:
            stubs[pc] = result

    for pc in handlers:
        p.cpu.hook_add(UC_HOOK_CODE, visit, begin=pc, end=pc)


def dust(rom, style, mirrored, mode):
    """Each style, or the caller's three saved registers for any other one."""
    p = fixture(rom)
    boss, near, far, count = OBJECT, 0x3000, 0x8000, 6
    p.put(BOSS, boss)
    for at, value, size in ((0x2C, 0x50000, 4), (0x30, 0x20000, 4), (0x8C, 0x10 if mirrored else 0, 2)):
        p.put(boss + at, value, size)
    p.put(POOL + 0x714, style)
    for register, value in ((UC_MIPS_REG_S1, near), (UC_MIPS_REG_S6, far), (UC_MIPS_REG_S4, count)):
        p.reg(register, value)
    if style == 0x42:
        near, far, count = 0x12C00, 0x1F400, 10
    elif style == 0x45:
        near, far, count = 0x3200, 0x1F400, 10
    node = p.get(POOL)
    made, puffs, draws, swaps, waits = [], [], [], [], []

    def create(p):
        puffs.append((p.reg(ARGS[0]), p.reg(ARGS[2]), p.reg(ARGS[3]), p.get(POOL + 0x6E0)))
        record = PARENT + 0x200 * len(made) if mode == "filled" else 0
        made.append(record)
        p.put(POOL + 0x6E0, record)

    def draw(p):
        draws.append(p.reg(ARGS[0]))
        return 0x100 * len(draws)

    stubs = dict.fromkeys((CREATE, RANDOM, SWAP, WAIT), 0)
    watch(p, stubs, {CREATE: create, RANDOM: draw, WAIT: lambda p: waits.append(p.reg(ARGS[0])),
                     SWAP: lambda p: swaps.append((p.reg(ARGS[0]), p.reg(ARGS[1])))})
    if execute(p, mode, DUST, set(), span((0x18, 4)), 0x8006BF10, end=EXIT, stubs=stubs) is None:
        return
    require(draws == [far - near] * count and waits == [10] * (count // 5), ("puffs", draws, waits))
    require(swaps == [(node, node)] * (count // 5 + 1), "near puff's controller")
    want, template, drawn = [], 0, 0
    for i in range(count + 1 + count // 5):
        fresh = i % 6 == 0                      # near puff, then five random ones
        if not fresh:
            drawn += 1
        distance = near if fresh else near + 0x100 * drawn
        want.append((3, 0x50000 + (distance if mirrored else -distance), 0x20A00, 0 if fresh else template))
        if fresh:
            template = made[i]
    require(puffs == want, ("positions and templates", puffs, want))
    require(all(p.get(record + 0x18) == -0x1F400 & 0xFFFFFFFF for record in made), "vertical speed")


# Actor type, distance, trait word and flags of the fighters of types 2 to 5.
RIVALS = ((0, 0x12FFF, 0, 0), (0, 0x13000, 0, 0), (0, 0x100, 0x200, 0), (0x1D, 0x100, 0, 0))
OTHERS = ((0xC, 0x100, 0, 0), (0, 0x100, 0, 0x100), None, (1, -0x12FFF, 0, 0))


def blast(rom, slots, rivals, mirrored, held, boss, mode):
    """The special to its exit with zero, one or enough free actors.

    With a boss distance, both boss flags are set and one actor stands for
    either boss.
    """
    p = fixture(rom)
    p.cpu.mem_write(phys(RESOURCE), bytes(payload(rom, "87")))
    # Entry 76 of the resident bank is not part of this file. Any valid entry does.
    p.put(0x80291C10, RESOURCE)
    p.put(RESOURCE + 0x130, p.get(RESOURCE))
    body, owner, base = OBJECT, PARENT, 0x80320000
    p.put(PLAYER, owner)
    p.put(PLAYER_ACTOR, body)
    p.put(owner + 0x6E0, body)
    p.put(POOL + 0x6E0, body)
    for at, value, size in ((0x2C, 0x40000, 4), (0x30, 0x20000, 4), (0x34, 0x300, 4), (0x5C, 7, 2),
                            (0x8C, 0x10 if mirrored else 0, 2)):
        p.put(body + at, value, size)
    p.put(0x8009A8DC, boss is not None)
    p.put(0x8009A8E0, boss is not None, 1)
    p.put(PENDING, 0, 1)
    p.put(BOSS, OBJECT + 0x1000)
    p.put(0x800C11DC, PARENT + 0x4000)
    p.put(OBJECT + 0x102C, 0x40000 + (boss or 0))
    fighters = {}
    for i, rival in enumerate(rivals):
        if rival:
            kind, distance, traits, flags = rival
            controller, actor = PARENT + 0x800 * (i + 1), OBJECT + 0x200 * (i + 1)
            fighters[i + 2] = controller
            p.put(controller + 0x6E0, actor)
            p.put(controller + 0x6BC, traits, 2)
            for at, value, size in ((0x2C, 0x40000 + distance, 4), (0x78, kind, 2), (0x64, flags, 4),
                                    (0x98, base, 4)):
                p.put(actor + at, value, size)
    first = p.get(FREE_ACTOR)
    second = p.get(first)
    if mode != "filled":
        p.put(first if slots else FREE_ACTOR, 0)
    reactions, installed, listed, freed, clones, waits, square = [], [], [], [], [], [], {}
    p.put(BUTTONS, 0x10 if held else 0, 2)

    def wait(p):
        waits.append(p.reg(ARGS[0]))
        record = p.get(POOL + 0x64C)
        if record:
            require(p.get(record + 0x98) >= STACK - 0x1000, "model on the stack")
            square[len(waits)] = p.get(record + 0x98)
        if len(waits) == 2 + 13 + held:         # two opening steps, thirteen shrinking ones
            p.put(BUTTONS, 0, 2)

    stubs = {**dict.fromkeys((BEGIN, SELECT, ADVANCE, WAIT, PAN, PLAY, STOP, ROTATE, INSERT, REMOVE, CLONE,
                              FIND, REACT, INSTALL, FREE_TEXTURE), 0), PALETTE: 0x141, TEXTURE: 0x25}
    watch(p, stubs, {
        WAIT: wait, FIND: lambda p: fighters.get(p.reg(ARGS[0]), 0),
        INSERT: lambda p: listed.append(p.reg(ARGS[0])), REMOVE: lambda p: freed.append(p.reg(ARGS[0])),
        INSTALL: lambda p: installed.append((p.reg(ARGS[0]), p.reg(ARGS[1]))),
        CLONE: lambda p: clones.append(p.reg(ARGS[1])),
        REACT: lambda p: reactions.append((p.reg(ARGS[0]), p.reg(ARGS[1])))})
    square_bytes = span((0x98, 4), (0x8C, 2))
    blast_bytes = span((0x10, 12), (0x2C, 12), (0x64, 4), (0x78, 2), (0x8C, 2), (0x9C, 4), (0xD8, 8),
                       (0x102, 2))
    writes = blast_bytes if slots else blast_bytes | square_bytes
    done = execute(p, mode, BLAST, span((0x64, 4)), writes, 0x8004C1F8 if slots else 0x8004BFD4,
                   end=LEAVE, stubs=stubs)
    if done is None:
        return
    light = first if slots or mode == "filled" else 0
    ball = second if mode == "filled" else 0
    require(listed == ([light, ball] if light else [ball]), ("only the square is tested", listed))
    require(freed == [light, ball] and clones == [FLASH], "both removed, one flash")
    require(waits == [4, 4] + [2] * 13 + [4] * held + [2] * 10, ("pace", waits))
    require(installed == ([(PARENT + 0x4000, STRONG_HIT)] if boss is not None and abs(boss) < 0x12D00 else []) and
            p.get(PENDING, 1) == (boss is not None and abs(boss) < 0x25900), "boss reactions")
    want = []
    for number in range(2, 6):
        rival = rivals[number - 2]
        if rival and rival[0] not in (0xC, 0x1D) and not rival[3] & 0x100:
            launched = abs(rival[1]) < 0x13000 and not rival[2] & 0x200
            controller = fighters[number]
            want.append((LAUNCH if launched else FREEZE, controller))
            require((p.get(controller + 0x6AA, 2), p.get(p.get(controller + 0x6E0) + 0x9E, 2)) ==
                    (FROZEN, 0xC1), "frozen state and palette")
    require(reactions == want, ("reactions", reactions, want))
    side = 0x3200 if mirrored else -0x3200
    require((p.get(ball + 0x2C), p.get(ball + 0x30), p.get(ball + 0x34)) == (0x40000 + side, 0x26400, 0x200),
            "blast before the player")
    require((p.get(ball + 0x9C), p.get(ball + 0x102, 2), p.get(ball + 0x64) & 0x2002) == (0x2500C1, 0x25, 0x2002),
            "blast record")


def cases(rom, mode):
    for style in (0x42, 0x45, 0):
        for mirrored in (False, True):
            yield dust(rom, style, mirrored, mode)
    for slots in ((2,) if mode == "filled" else (0, 1)):
        for rivals, mirrored, held, boss in ((RIVALS, False, 0, None), (OTHERS, True, 7, -0x12CFF),
                                             (RIVALS, True, 1, 0x12D00), (OTHERS, False, 0, 0x25900)):
            yield blast(rom, slots, rivals, mirrored, held, boss, mode)


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    image = read_rom(parser.parse_args().rom)
    total = sum(1 for state in MODES for _ in cases(image, state))
    print(f"Two functions, {total} filled, writable and protected record cases passed")
