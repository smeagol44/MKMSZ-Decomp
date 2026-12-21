"""Check the tagged constructor restart, including its late player test."""
import argparse
from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_A0
from engine_contracts import Probe, CURRENT, SENTINEL
from layout import read_rom, require
from traces.render.trace_opponent_camera import HERO, RIVAL, RESTART, WAIT, references

TABLE = 0x80320000


def exercise(rom, index, floor, early, dx, dy, expected):
    p = Probe(rom)
    p.run(0x80028280, 0x800282F4)
    player = p.run(0x8002830C, args=(1, 0x80028EAC))[0]
    p.put(0x802C1AC0, player)
    p.put(player + 0x6E0, HERO)
    p.put(0x80111FF0, TABLE)
    p.run(0x800719F0, args=(0, 8))
    enemy = p.get(SENTINEL)
    require(p.get(enemy + 8) == 0x80071B20 and p.get(enemy + 0x6E4) == 0, "ordinary stream")
    # No ordinary nonzero tag has been identified. Force only that inherited
    # argument and observe the stock constructor choosing the other entry.
    p.put(enemy + 0x6E4, 0x8000 | index)
    p.put(CURRENT, enemy)
    p.put(RIVAL + 0x78, 8, 2)
    p.run(0x80071B20, RESTART, stubs={0x8002FCDC: RIVAL, 0x8002FE20: 0,
                                      0x80024650: 0, 0x80031724: 0, 0x80030484: 0})
    require(p.get(enemy + 8) == 0x80003700 and p.get(enemy + 0x69C) == 0x8000 | index, "restart")
    p.put(enemy + 0x6B4, floor & 0xFFFFFFFF)
    y = floor if floor < 30000 else 1200
    p.put(RIVAL + 0x30, 1200)
    p.put(HERO + 0x2C, (dx << 8) & 0xFFFFFFFF)
    p.put(HERO + 0x30, (y + (dy << 8)) & 0xFFFFFFFF)
    flags = TABLE + index*184 + 0x14
    p.put(flags, 0x10000)
    seen = []

    def step(cpu, pc, *_):
        if pc in (WAIT, 0x80030484, 0x800304C0):
            seen.append((pc, cpu.reg_read(UC_MIPS_REG_A0)))
        if pc == WAIT and len(seen) == 3:
            require(p.get(flags) == 0x14000, "initial flag")
        if pc == WAIT and len(seen) == 4:
            p.put(HERO + 0x2C, 0)
            p.put(HERO + 0x30, y & 0xFFFFFFFF)

    p.cpu.hook_add(UC_HOOK_CODE, step)
    p.run(0x80003700, RESTART, stubs={0x8000B8A0: 0, 0x80008B00: 0, 0x80008408: 0,
                                     0x800343E8: early, 0x80030484: 0, 0x800304C0: 0, WAIT: 0})
    if early:
        require(not seen and p.get(flags) == 0x10000 and p.get(enemy+8) == 0x80007C48, "early")
        return
    require(seen == [(0x80030484, 40), (0x800304C0, RIVAL)] + [(WAIT, 2)]*expected +
            [(0x800304C0, RIVAL), (WAIT, 6)], "distance path")
    require(p.get(flags) == 0x14000 | index and p.get(enemy+8) == 0x80003B54, "handoff")
    require(p.get(RIVAL+0x30) == y & 0xFFFFFFFF, "floor")


def main(rom):
    references(rom)
    for bank, stores in (("global", [0x80063604, 0x8006591C, 0x80071AB8]),
                         ("overlay_water", [0x802ECF68]), ("overlay_wind", [0x802ED894])):
        p = Probe(rom, bank)
        for site in stores:
            require(p.get(site) & 0xFC1FFFFF == 0xAC0006E4, "review inherited stream store")
    for floor in (-1024, 29999, 30000):
        for index in (0, 2):
            exercise(rom, index, floor, 0x4000, 0, 0, 0)
            for dx, dy, expected in ((0, 0, 1), (128, 0, 1), (-128, -1, 2),
                                     (0, 129, 2), (65536, 0, 1), (50000, 1, 1)):
                exercise(rom, index, floor, 0, dx, dy, expected)
    print("Five zero-stream producers and 42 synthetic tagged constructor restarts verified")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    main(read_rom(parser.parse_args().rom))
