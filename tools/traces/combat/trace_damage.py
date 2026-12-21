"""Stock N64 controller damage and Earth reaction dispatch with synthetic participants."""
import argparse
from itertools import product

from engine_contracts import ARGS, CURRENT, MESSAGE, OBJECT, PARENT, Probe, STATE
from layout import read_rom, require

PLAYER = 0x802C1AC0
HP = PARENT + 0x654
ACTION = PARENT + 0x6AA
FLAGS = PARENT + 0x6BC


def target(rom):
    p = Probe(rom)
    p.put(PARENT + 0x6E0, OBJECT)
    p.put(PLAYER, PARENT)
    p.put(HP, 100, 2)
    return p


def matrix(rom):
    p = target(rom)
    cases = 0
    for player, override, held, half, formula, shield, kind in product((0, 1), repeat=7):
        p.put(PLAYER, PARENT if player else STATE)
        p.put(0x8009F740, override)
        p.put(ACTION, 0x504 if held else 0x503, 2)
        p.put(OBJECT + 0x64, half << 11)
        p.put(FLAGS, 0x1000 | formula << 13 | shield << 14, 2)
        p.put(OBJECT + 0x78, 0x1D if kind else 0x1E, 2)
        for hp, amount in ((100, 31), (7, 7), (6, 7), (0, 0), (0x8000, 0), (1, 0xFFFF)):
            p.put(HP, hp, 2)
            p.put(MESSAGE, amount, 2)
            cancelled = held or shield or kind or (override and player)
            effective = 0 if cancelled else amount // (2 ** (half + formula))
            remaining = (hp - effective) % 65536
            if remaining >= 32768:
                remaining = 0
            status = p.run(0x8002E1FC, args=(PARENT, MESSAGE))[0]
            require((p.get(MESSAGE, 2), p.get(HP, 2), status) ==
                    (effective, remaining, 0x4000 if remaining else 0x8000), ("damage", cases))
            cases += 1
    return cases


def reuse(rom):
    p = target(rom)
    p.put(MESSAGE, 31, 2)
    for flags, amount, hp in ((0x2000, 15, 85), (0x2000, 7, 78), (0x4000, 0, 78), (0, 0, 78)):
        p.put(FLAGS, flags, 2)
        p.run(0x8002E1FC, args=(PARENT, MESSAGE))
        require((p.get(MESSAGE, 2), p.get(HP, 2)) == (amount, hp), "retained damage")


def earth(rom):
    # Enter the whole child. Stub randoms, delay, successful actor construction
    # and three player bounds. Let the original damage and dispatch code run.
    cases = 0
    for action, flags, hp in product((0, 0x700, 0x701, 0x504), (0, 0x2000, 0x4000), (1, 100)):
        p = target(rom)
        p.put(HP, hp, 2)
        p.put(ACTION, action, 2)
        p.put(FLAGS, flags, 2)
        p.put(CURRENT, STATE)
        p.put(STATE + 0x6E0, MESSAGE)
        p.put(0x802E73DC, OBJECT)
        p.put(0x802E7DC8, 2, 2)
        p.put(MESSAGE + 0x2C, 0x2000)
        p.put(MESSAGE + 0x30, 0x2000)
        p.run(0x80068DC4, end=0x8002E078, stubs={
            0x80015F80: 1, 0x80028794: 0, 0x80015FD8: 0, 0x8005F368: 1,
            0x80031494: 0, 0x80031508: 0, 0x80031540: 0x4000,
        })
        amount = 4 if action in (0x700, 0x701) else 8
        if action == 0x504 or flags == 0x4000:
            amount = 0
        elif flags == 0x2000:
            amount //= 2
        entry = 0x80053988 if amount == 4 else 0x80068D14
        require(p.get(HP, 2) == max(0, hp - amount) and p.get(PARENT + 0x6F0) == entry and
                (p.reg(ARGS[0]), p.reg(ARGS[1])) == (entry, PARENT), ("Earth", cases))
        cases += 1
    return cases


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    reuse(rom)
    print("damage cases", matrix(rom), "retained calls 4, Earth dispatches", earth(rom))
