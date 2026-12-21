"""Confirm the indirect entry, aim gates and restart frame using stock code."""

import argparse
from itertools import product

from unicorn.mips_const import UC_MIPS_REG_A0, UC_MIPS_REG_SP

from engine_contracts import CURRENT, OBJECT, PARENT, POOL, STACK, STRIDE, Probe
from layout import read_rom, require

AIM = 0x8000C6D8
DEFAULT, TESTED, UP, DOWN = 0x8000C600, 0x8000C628, 0x8000C688, 0x8000C6B0
COUNT, SAVED = 0x802E7DF4, 0x801AE480
RESTART, FALLBACK = 0x8007CB84, 0x8000B830


def entries(p):
    # Real four-band choices, including the two alternatives for kind 0x15.
    for band, table in enumerate((0x800A32B4, 0x800A34C8, 0x800A370C, 0x800A3948)):
        for kind in (0x15, 0x16, 0x17):
            actions = p.get(table + 4 * kind)
            expected = [AIM]
            if kind == 0x15 and band < 2:
                expected.append((0x80004E4C, 0x8000C958)[band])
            require(p.get(actions) == len(expected), (band, kind))
            for i, entry in enumerate(expected, 1):
                require(p.get(actions + 4 * i) == entry, (band, kind, i))
                p.reg(UC_MIPS_REG_SP, STACK)
                # Stop at the actual indirect destination. Only the random
                # choice is supplied, using the one-based result.
                p.run(0x80007914, entry, args=[actions], stubs={0x80015F80: i})


def expected_target(dx, dy, test):
    run = abs(dx // 256)
    if run == 0 or run >= 450:
        return DEFAULT
    slope = (abs(dy) // run) * (-1 if dy < 0 else 1)
    if abs(slope) >= 512:
        return None
    if abs(slope) > 128:
        return UP if slope < 0 else DOWN
    return TESTED if test == 0x8000 else DEFAULT


def check(p, dx, dy, kind, test):
    p.reg(UC_MIPS_REG_SP, STACK)
    p.put(CURRENT, POOL)
    p.put(0x802C1AC0, POOL + STRIDE)
    p.put(POOL + 0x6E0, OBJECT)
    p.put(POOL + STRIDE + 0x6E0, PARENT)
    for actor, x, y in ((OBJECT, 0, 0), (PARENT, dx, dy)):
        p.put(actor + 0x2C, x & 0xFFFFFFFF)
        p.put(actor + 0x30, y & 0xFFFFFFFF)
    p.put(POOL + 0x6D8, kind, 2)
    p.put(POOL + 0x6F0, AIM)
    p.put(COUNT, 1)
    p.put(SAVED + 4, 0)
    target = expected_target(dx, dy, test)
    # Supply the other actor test. Never follow the context switch or
    # execute the next decision. Neither actor is allocated in this slice.
    p.run(AIM, RESTART if target else FALLBACK, stubs={0x800349C0: test})
    save = target and kind in (2, 3)
    require(p.get(COUNT) == (2 if save else 1), "save depth")
    require(p.get(SAVED + 4) == (AIM if save else 0), "prior entry")
    require(p.get(POOL + 0x6F0) == (target or AIM), "saved entry")
    if target:
        require(p.reg(UC_MIPS_REG_A0) == POOL + 8 and p.get(POOL + 8) == target, "entry")
        require(p.get(POOL + 12) == p.get(POOL + 16) == POOL + 0x620, "stack")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    p = Probe(read_rom(parser.parse_args().rom))
    entries(p)
    cases = 0
    for dx, kind, test in product(
        (-450*256, -449*256-1, -449*256, -257, -1, 0, 1, 255, 256, 257, 450*256-1, 450*256),
        (1, 2, 3, 4), (0, 0x8000)
    ):
        # Include non-integral negative quotients to distinguish truncation.
        for slope in (-512, -511, -129, -128, 0, 128, 129, 511, 512):
            dy = slope * max(1, abs(dx // 256)) - (slope < 0 and abs(dx // 256) > 1)
            check(p, dx, dy, kind, test)
            cases += 1
    print(f"PASS: 12 action lists, 14 indirect calls, {cases} aim and restart cases")


if __name__ == "__main__":
    main()
