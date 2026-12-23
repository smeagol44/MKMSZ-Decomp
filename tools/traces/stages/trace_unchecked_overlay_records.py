"""Run the last overlay functions whose null record accesses the source names.

Wind, Water, Prison and Fortress under forced empty actor or controller
pools. The harness and its limits are those of unchecked_records. Every
direct call is modeled unless a case keeps it, so waits, animation, drawing
and sound do nothing. Positions, timers and services are supplied. No case
shows that a shortage occurs in play or what a console maps at address zero.
"""
from argparse import ArgumentParser
from struct import unpack_from

from unicorn import UC_ERR_READ_PROT, UC_ERR_WRITE_PROT, UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_S1

from engine_contracts import ARGS, FREE_ACTOR, FREE_CONTROLLER, OBJECT, PARENT, POOL, RETURN, ROW, phys
from layout import read_rom, require
from traces.actors.trace_script_contracts import ADVANCE, WAIT
from traces.actors.trace_unchecked_records import (
    EXIT, FREE_PALETTE, FREE_TEXTURE, MODES, PALETTE, REMOVE, TEXTURE, execute, span,
)
from traces.stages.trace_prison_intro import RESOURCE, payload
from traces.stages.trace_unchecked_stage_records import PICKUPS, PLAYER_ACTOR, STEP, begin, calls

SELECTOR, CLONE, ALLOCATE, RANDOM = 0x800281A0, 0x8002830C, 0x800245A4, 0x80015F80
TRIGGERS, STAGE, FLOORS = 0x801114F4, 0x802C18F8, 0x80111FFC
HERO, SPARE = OBJECT + 0x200, OBJECT + 0x400
DRAFT, DEBRIS = (0x802EFB68, 0x802EFEC8), (0x802F208C, 0x802F22D8)
FLOOD, ATTACKERS = (0x802EFD78, 0x802F0A84), (0x802F0754, 0x802F0D54)
GATE, MIRROR = (0x802ECF7C, 0x802ED39C), (0x802F0DD8, 0x802F112C)


def services(p, extent, *kept, **results):
    """Model every direct call of one function except the kept targets."""
    stubs = {}
    for pc in range(*extent, 4):
        ins = p.get(pc)
        target = 0x80000000 | (ins & 0x3FFFFFF) << 2
        if ins >> 26 == 3 and target not in kept:
            stubs[target] = 0
    known = {"palette": PALETTE, "texture": TEXTURE, "random": RANDOM}
    for name, value in results.items():
        require(known[name] in stubs, ("not called", name))
        stubs[known[name]] = value
    return stubs


def at(p, pc, action):
    p.cpu.hook_add(UC_HOOK_CODE, lambda *_: action(), begin=pc, end=pc)


def symbol(name):
    for line in open("config/symbols.ld"):
        if line.startswith(name + " = "):
            return int(line.split("=")[1].strip(" ;\n"), 16)
    raise ValueError(name)


def debris(rom, mode):
    p = begin(rom, "overlay_wind", "87", 0x80291C10, mode)
    p.put(0x802F6636, 2, 2)
    p.put(TRIGGERS, ROW)
    p.put(0x802F6878 + 4, 5)
    for i, value in enumerate((900, -300 & 0xFFFFFFFF, 40)):
        p.put(ROW + 60 * 5 + 4 * i, value)
    p.put(0x802F69C4, 0x141)
    p.put(0x802F69E0 + 12, 1)
    p.put(POOL + 0x6E0, 3)
    p.put(POOL + 0x714, 1)
    released = calls(p, REMOVE, FREE_TEXTURE)
    writes = span((0x2C, 12), (0x64, 4), (0x8C, 2), (0x9C, 4), (0xD8, 4))
    done = execute(p, mode, DEBRIS, set(), writes, 0x802F211C, end=EXIT,
                   stubs=services(p, DEBRIS, SELECTOR, texture=0x25))
    if done is None:
        require(p.get(0x802F69E0 + 12) == 1 and not released, "slot busy at the fault")
        return
    actor = p.get(POOL + 0x6E0)
    require(bool(actor) == (mode == "filled") and not p.get(0x802F69E0 + 12) and
            released == [(REMOVE, actor), (FREE_TEXTURE, 0x25)], ("released", released))
    require((p.get(actor + 0x2C), p.get(actor + 0x30), p.get(actor + 0x34)) ==
            (900 << 8, -300 << 8 & 0xFFFFFFFF, 40 << 8) and p.get(actor + 0x9E, 2) == 0xC1 and
            p.get(POOL + 0x6B4) == 200 << 8, "source position and palette")


def draft_state(rom, x):
    p = begin(rom, "overlay_wind", "87", 0x80291C10, "filled")
    p.cpu.mem_write(phys(0x802ECE30), bytes(payload(rom, "A2")))
    raw = bytes(payload(rom, "7F"))
    pos = 4
    for stride in (60, 184, 184):
        pos += 4 + stride * unpack_from(">I", raw, pos)[0]
    count = unpack_from(">I", raw, pos)[0]
    p.cpu.mem_write(phys(ROW), raw[pos + 4:pos + 4 + count * 60])
    p.put(TRIGGERS, ROW)
    # The sound process opens both rows. A second controller is the player.
    for i in (29, 30):
        p.put(ROW + 60 * i + 20, 1)
    player = p.run(CLONE, args=(1, RETURN))[0]
    p.put(player + 0x6E0, OBJECT)
    p.put(OBJECT + 0x7C, OBJECT + 0x108)
    p.put(OBJECT + 0x2C, x << 8)
    p.put(OBJECT + 0x30, p.get(ROW + 60 * 30 + 4) << 8 & 0xFFFFFFFF)
    return p


FOUND = (0x80028510, 0x80034B6C, 0x80031508, 0x80031540, 0x80031494, 0x800314CC)


def draft(rom, mode):
    p = draft_state(rom, 30032)
    child = p.get(FREE_CONTROLLER)
    if mode != "filled":
        p.put(FREE_CONTROLLER, 0)
    speed = p.get(ROW + 60 * 29 + 56) + 0x800
    done = execute(p, mode, DRAFT, set(), span((0x6E0, 4)), 0x802EFDF4, end=WAIT,
                   stubs=services(p, DRAFT, CLONE, *FOUND))
    width = p.get(ROW + 60 * 29 + 12)
    pull = (width << 8) // (p.get(ROW + 60 * 29) + (width >> 1) - 30032) * speed >> 8
    require(p.get(OBJECT + 0x2C) == (30032 << 8) + (pull >> 7) + (pull >> 8), "pulled position")
    if done is None:
        require(p.get(ROW + 60 * 30 + 20) == 1, "row still open at the fault")
        return
    require(p.reg(ARGS[0]) == 2 and not p.get(ROW + 60 * 30 + 20), "torn player closes the row")
    require(p.get((child if mode == "filled" else 0) + 0x6E0) == OBJECT, "burst owner")


def edges(rom):
    """The right edge gives a zero divisor and the compiler's break 7."""
    for x, end in ((30183, 0x802EFC94), (30184, 0x802EFC78)):
        p = draft_state(rom, x)
        p.run(DRAFT[0], end, stubs=services(p, DRAFT, *FOUND))


def flood(rom, mode):
    p = begin(rom, "overlay_water", "49", PICKUPS, mode)
    p.put(STAGE, 2, 2)
    p.put(0x802F2E90, 1)
    p.put(TRIGGERS, ROW)
    for i, value in enumerate((1000, 500, 0, 400, 300)):
        p.put(ROW + 60 * 15 + 4 * i, value)
    for name, at_address in (("textures", 0x80340000), ("scene_objects", 0x80350000),
                             ("scene_blocks", 0x80370000)):
        p.put(symbol(name), at_address)
    p.put(PARENT + 0x6B0, 1, 2)
    p.reg(UC_MIPS_REG_S1, 0x1234)
    node, passes = 0x80380000, []
    at(p, WAIT, lambda: passes.append(p.get(ROW + 60 * 15)))
    # Trigger 75 ends the script once the surface has stopped.
    at(p, WAIT, lambda: len(passes) == 260 and p.put(0x802F2E74, 3))
    stubs = services(p, FLOOD, ALLOCATE)
    stubs.update({0x8002018C: node, 0x8001C81C: 0x91})
    writes = span((0x64, 6), (0x68, 2), (0x7C, 4), (0x8C, 2), (0x98, 4), (0x9C, 4))
    done = execute(p, mode, FLOOD, set(), writes, 0x802F0108, end=EXIT, stubs=stubs)
    if done is None:
        require(not p.get(0x802F2E74), "flood not started at the fault")
        return
    actor = p.get(POOL + 0x6E0)
    require(bool(actor) == (mode == "filled") and p.get(actor + 0x9E, 2) == 0x1234 - 128,
            "palette from the incoming word")
    require(p.get(actor + 0x7C) == actor + 0x108 and p.get(actor + 0x98) == RESOURCE, "actor")
    require(passes[-1] == 1000 - 2464 & 0xFFFFFFFF and p.get(STAGE, 2) == 4, "surface travel")


def attackers(rom, missing, mode):
    """Both figures strike on the first pass. The 30th pass reloads."""
    p = begin(rom, "overlay_prison", "8F", 0x80112008, "filled")
    p.put(POOL + 0x6F4, PARENT + 0x800)
    p.put(PARENT + 0x654, 77, 2)
    p.put(HERO + 0x2C, 0x44A1E8)
    p.put(HERO + 0x34, 0x4321)
    first = p.get(FREE_ACTOR)
    if mode != "filled":
        p.put({"both": FREE_ACTOR, "second": first, "clone": FREE_CONTROLLER}[missing], 0)
    ends = 0x80390000
    at(p, ADVANCE, lambda: p.put(POOL + 0x6E4, ends))
    owners = []
    at(p, 0x80064D08, lambda: owners.append(p.get(POOL + 0x714)))
    placed = span((0x2C, 8), (0x5C, 2), (0x64, 4), (0x8C, 2), (0x9C, 4), (0xD8, 4), (0x14, 4))
    reads = span((0x2C, 8), (0x64, 4)) | (span((0x14, 4)) if missing == "both" else set())
    fault = 0x802F0818
    if missing == "clone":
        placed, reads, fault = span((0x6E0, 4)), set(), 0x802F0C28
    reload = 0x80035F38
    stubs = services(p, ATTACKERS, SELECTOR, CLONE, palette=0x141)
    done = execute(p, mode, ATTACKERS, reads, placed, fault, end=reload, stubs=stubs)
    if done is None:
        # The first blow releases the capture before it requests the blood.
        require(p.get(PARENT + 0x800 + 0x6F4) == (missing == "clone"), "capture at the fault")
        return
    require(p.get(PARENT + 0x800 + 0x6F4) == 1 and p.get(STAGE, 2) == 5 and
            p.get(0x801AE4C0, 2) == 77, "released capture and retry point")
    # Two zero figures share one record, so both start at the second X.
    left = 0x412FE8 if missing == "both" and mode != "filled" else 0x44A1E8
    require(owners[:2] == [left - 0x6400, 0x412FE8 + 0x6400], ("wounds", owners[:2]))


def exit_gate(rom, right, mode):
    p = begin(rom, "overlay_fortress", "30", PICKUPS, "filled")
    boss, start, passes = OBJECT + 0x600, 0x80390000, []
    p.put(0x802C1900, boss)
    p.put(boss + 0x8C, 0 if right else 0x10, 2)
    p.put(PARENT + 0x654, 1, 2)
    p.put(HERO + 0x2C, 0)
    p.put(0x8009FBE8, 1, 2)
    p.put(POOL + 0x6E4, start)
    p.put(SPARE + 4, PARENT + 0x800)
    p.put(SPARE + 0x8C, 0x1040, 2)
    p.put(SPARE + 0x9C, 0x0025_0141 - 128)
    owner = SPARE if mode == "filled" else 0
    if mode == "writable":
        p.put(0x8C, 0x1040, 2)
        p.put(0x9C, 0x0025_0141 - 128)
    at(p, 0x8005EF5C, lambda: p.put(POOL + 0x6E0, owner))
    at(p, STEP, lambda: p.put(POOL + 0x6E4, p.get(POOL + 0x6E4) + 8))
    at(p, WAIT, lambda: passes.append(p.get(0x8009FBE8, 2)))
    beyond = 0x55731 if right else -0x55731 & 0xFFFFFFFF
    at(p, WAIT, lambda: len(passes) == 12 and p.put(HERO + 0x2C, beyond))
    seen = calls(p, 0x80028408, ADVANCE, REMOVE, FREE_TEXTURE, FREE_PALETTE)
    reads = span((4, 4), (0x2C, 4), (0x8C, 2), (0x9C, 4))
    writes = span((0x88, 4), (0x8C, 2))
    done = execute(p, mode, GATE, reads, writes, 0x802ED03C, UC_ERR_READ_PROT, end=EXIT,
                   stubs=services(p, GATE))
    if done is None:
        require(not seen, "nothing released at the fault")
        return
    require(passes[:12] == [1] * 10 + [0] * 2, "boss released after ten passes")
    # Twelve forward steps, then every earlier position in reverse.
    require(seen == [(0x80028408, p.get(owner + 4)), *[(ADVANCE, owner)] * 11, (REMOVE, owner),
                     (FREE_TEXTURE, 0x25), (FREE_PALETTE, 0x141)], ("gate calls", seen))
    require(p.get(0x802F177A, 2) == 2 and p.get(owner + 0x88) == 448 << 16 | 448 and
            p.get(owner + 0x8C, 2) == (0x50 if right else 0x40), "gate actor")


def mirror(rom, side, mode):
    p = begin(rom, "overlay_fortress", "87", 0x801AE714, mode)
    p.put(POOL + 0x680, PARENT)
    p.put(HERO + 0x2C, side * 0x1000 & 0xFFFFFFFF)
    p.put(HERO + 0x8C, 0x10 if side < 0 else 0, 2)
    p.put(symbol("scene_floors"), 0x80390000)
    p.put(0x80390004, -90 & 0xFFFFFFFF)
    # The motion service is modeled as one step to the opponent.
    at(p, STEP, lambda: p.put(p.get(POOL + 0x6E0) + 0x2C, -side * 0x5000 & 0xFFFFFFFF))
    speeds, kinds = [], []
    at(p, 0x8002B1EC, lambda: speeds.append(p.reg(ARGS[1])))
    at(p, 0x8002E078, lambda: kinds.append((p.reg(ARGS[0]), p.reg(ARGS[1]))))
    reads = span((0x2C, 4), (0x78, 2), (0x8C, 2))
    writes = span((0x2C, 8), (0x5C, 2), (0x64, 4), (0x78, 2), (0x8C, 2), (0x9C, 4), (0xD8, 4))
    if side > 0:
        reads -= span((0x8C, 2))
    done = execute(p, mode, MIRROR, reads, writes, 0x802F0F00,
                   stubs=services(p, MIRROR, SELECTOR, palette=0x141, texture=0x25))
    if done is None:
        require(not kinds, "opponent untouched at the fault")
        return
    actor = p.get(POOL + 0x6E0)
    require(bool(actor) == (mode == "filled") and speeds == [side * 0x90000 & 0xFFFFFFFF] and
            kinds == [(0x800443B0, PARENT)], ("approach", speeds, kinds))
    require(p.get(actor + 0x30) == -90 << 8 & 0xFFFFFFFF and
            p.get(HERO + 0x8C, 2) == (0x10 if side > 0 else 0), "floor and facing")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    image = read_rom(parser.parse_args().rom)
    edges(image)
    for state in MODES:
        debris(image, state)
        draft(image, state)
        flood(image, state)
        for shortage in ("both", "second", "clone"):
            attackers(image, shortage, state)
        for value in (False, True):
            exit_gate(image, value, state)
        for value in (-1, 1):
            mirror(image, value, state)
    print("Six overlay functions: 30 record cases and both sides of the zero divisor passed")
