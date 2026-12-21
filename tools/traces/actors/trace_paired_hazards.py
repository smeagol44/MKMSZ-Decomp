"""Run the two stock ID lists with controlled geometry and stock frame advancement.

No full stage or input simulation. The sound and RNG returns are modeled.
See docs/campaigns/omega/13/omega13-hazards.md for the scoped origins and ownership limits.
"""
from argparse import ArgumentParser
from struct import unpack_from

from unicorn import (
    UC_ERR_WRITE_PROT, UC_HOOK_CODE, UC_HOOK_MEM_WRITE, UC_PROT_EXEC, UC_PROT_READ, UcError,
)
from unicorn.mips_const import UC_MIPS_REG_PC

from engine_contracts import ARGS, DESCRIPTOR, FREE_CONTROLLER, OBJECT, PARENT, POOL, STATE, phys
from layout import BASE, DELTA, read_rom, require
from traces.combat.trace_combat_stores import CLONE, MASK, world
from traces.audio.trace_geometry_sound import payload
from workpkg import MAX_TAIL, closing_jump_target, epilogue_word, tail_references

ENTRY, END, AGAIN = 0x8003B340, 0x8003BA20, 0x8003BA28
INSTALL, STORE, FATAL, REACT = 0x80032CD4, 0x8003B9C4, 0x8003B150, 0x8004EB70
MODELS, FRAMES, PLAYER_ACTOR = 0x80322000, 0x80340000, 0x80302000
ROUTES = (("9C", 0x802F5C70, 0), ("9E", 0x802F155C, 0x802F1584))


def check_tail(rom):
    tail, stop = 0x8003BA30, 0x8003BA64
    body = rom[ENTRY - DELTA:tail - DELTA]
    require(closing_jump_target(body, ENTRY) == 0x8003B4F0, "back edge")
    words = unpack_from(">13I", rom, tail - DELTA)
    require(len(words) <= MAX_TAIL and all(map(epilogue_word, words))
            and words[-2:] == (0x03E00008, 0), "detached epilogue")
    skip = set(range(tail - DELTA, stop - DELTA, 4))
    require(not tail_references(rom, "global", tail - 4, stop, skip), "delay or tail references")


def model(index):
    return MODELS + index * 0x48


def fixture(rom, route, slots, distance, hp):
    p = world(rom, slots)
    file_id, first, second = route
    bank = payload(rom, file_id)
    p.cpu.mem_write(phys(BASE), bank)
    p.put(PARENT + 0x714, first)
    p.put(PARENT + 0x718, second)
    p.put(0x80111FF8, MODELS)
    lists = []
    for group, address in enumerate([first, second] if second else [first]):
        count = p.get(address, 2)
        ids = unpack_from(f">{count}h", bank, address + 2 - BASE)
        require(count == 18 and len(set(ids)) == 18 and min(ids) >= 0, "stage list")
        lists.append(ids)
        frames = FRAMES + 0x1000 * group
        p.put(model(ids[0]) + 0x3A, 32, 2)
        p.put(model(ids[0]) + 0x3C, frames)
        for i, index in enumerate(ids):
            for offset in (0x2C, 0x30, 0x34):
                p.put(model(index) + offset, i * 2000 + group * 10)
        for index in range(32):
            for offset in (20, 24, 28):
                p.put(frames + index * 32 + offset, group * 10)
    p.put(0x802E73DC, PLAYER_ACTOR)
    p.put(STATE + 0x6E0, PLAYER_ACTOR)
    p.put(STATE + 0x654, hp, 2)
    p.put(STATE + 0x714, 0xABCDEF)
    p.put(0x802E7DC8, 3, 2)
    p.put(0x8009F740, 0)
    p.put(0x802C0FF0, 7)
    p.put(PLAYER_ACTOR + 0x2C, distance << 8)
    p.put(PLAYER_ACTOR + 0x30, 600 << 8)
    p.put(PLAYER_ACTOR + 0x34, 321)
    p.put(PLAYER_ACTOR + 0x78, 4, 2)
    p.put(PLAYER_ACTOR + 0x7C, DESCRIPTOR)
    p.put(DESCRIPTOR + 4, 300, 2)
    p.put(DESCRIPTOR + 6, 1, 2)
    p.put(DESCRIPTOR + 12, 150, 2)
    return p, lists


def test(rom, route, frame, distance, hp=100, slots=1, protected=False, repeat=False):
    p, lists = fixture(rom, route, slots, distance, hp)
    writes, calls, audio = [], [], []
    if repeat:
        p.put(PLAYER_ACTOR + 0x64, 0x800)
    if protected:
        p.cpu.mem_protect(0, 0x1000, UC_PROT_READ | UC_PROT_EXEC)

    def observe(_, pc, *_args):
        if pc == CLONE + 4:
            calls.append((p.reg(ARGS[0]), p.reg(ARGS[1]), p.get(FREE_CONTROLLER)))
        elif pc == 0x80064DD0:
            audio.append((p.reg(ARGS[0]), p.reg(ARGS[3])))

    def write(_, access, address, size, value, data):
        pc = p.reg(UC_MIPS_REG_PC)
        if ENTRY <= pc < END:
            writes.append((pc, phys(address), size, value & MASK))

    for pc in (CLONE + 4, 0x80064DD0):
        p.cpu.hook_add(UC_HOOK_CODE, observe, begin=pc, end=pc)
    for base in (0, POOL):
        p.cpu.hook_add(UC_HOOK_MEM_WRITE, write, begin=phys(base), end=phys(base) + 0x71F)
    stubs = {0x80015F80: frame - 1, 0x80065388: 100, 0x800650EC: 64, 0x80064DD0: 0}
    before = p.get(0x6E0)
    try:
        p.run(ENTRY, END, stubs=stubs, count=100000)
        require(not protected, "missing protected store")
    except UcError as error:
        require(protected and error.errno == UC_ERR_WRITE_PROT and p.get(0x6E0) == before,
                ("unexpected fault", error))
    require(audio == ([(0x30 if frame == 9 else 0xAB, min(100, (550 - distance) >> 2))]
                      if frame in (9, 29) else []), ("sound", audio))
    if not protected:
        for group, ids in enumerate(lists):
            for i, index in enumerate(ids):
                row = model(index)
                require(p.get(row + 0x44) == frame and
                        all(p.get(row + off) == i * 2000 + group * 10
                            for off in (12, 16, 20, 44, 48, 52)), "origins and live XYZ")
    hit = frame in (9, 10, 29, 30) and distance < 250
    if hit and (distance < 20 or not hp):
        base = POOL if slots else 0
        require(calls == [(0x15, 0x800604CC, base)] and
                writes == [(STORE, phys(base) + 0x6E0, 4, PLAYER_ACTOR)], ("publication", calls, writes))
        args = [(distance - 300) * 256 & MASK, (distance + 300) * 256, 600 * 256,
                602 * 256, 321, 18]
        for c in (PARENT, base) if base else (PARENT,):
            require([p.get(c + 0x6F4 + i * 4) for i in range(6)] == args, "burst arguments")
        require(p.get(PLAYER_ACTOR + 0x5C, 2) == 8 and
                p.get(STATE + 8) == (0 if protected else FATAL), "layer and action")
        if not protected:
            require(p.get(base + 0x6E0) == PLAYER_ACTOR, "store committed")
    else:
        require(not calls and not writes, "no burst")
        require(p.get(STATE + 8) == (REACT if hit else 0), "reaction")
        if hit:
            require(p.get(STATE + 0x654, 2) == hp - (5 if repeat else 10)
                    and p.get(STATE + 0x6F0) == REACT and p.get(STATE + 0x714) == 0,
                    "damage and saved entry")
    if repeat:
        # Continue at the back edge after a modeled two-tick wait.
        p.run(AGAIN, END, stubs=stubs, count=100000)
        require(p.get(STATE + 0x654, 2) == hp - 7, "second hit reuses the halved damage")


def wake_boundary(rom, route, x, y, active):
    p, lists = fixture(rom, route, 0, x, 100)
    p.put(PLAYER_ACTOR + 0x30, y << 8)
    p.run(ENTRY, 0x80028794, stubs={0x80015F80: 10, 0x80065388: 100}, count=100000)
    require(p.reg(ARGS[0]) == 2, "wait duration")
    for ids in lists:
        require(all(p.get(model(i) + 0x44) == 10 + active for i in ids), "whole-list wake")


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    check_tail(rom)
    for route in ROUTES:
        wake_boundary(rom, route, 685, 900, True)
        wake_boundary(rom, route, 686, 900, False)
        wake_boundary(rom, route, 685, 901, False)
        for slots, protected in ((1, False), (0, False), (0, True)):
            test(rom, route, 9, 19, slots=slots, protected=protected)
        test(rom, route, 9, 20, repeat=True)
        test(rom, route, 10, 20, hp=0)
        test(rom, route, 29, 249)
        test(rom, route, 30, 250)
        test(rom, route, 11, 0)
        print(route[0], "three wake and eight hazard cases passed")


if __name__ == "__main__":
    main()
