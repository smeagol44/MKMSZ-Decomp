"""Run every reviewed variable shift with all 256 byte counts.

TARGET_SHIFT_COUNT passes a count to the target instruction unmasked and
masks it for every other compiler. This checks that each stock site is one
bare SLLV or SRAV without a mask before it, and that the emulated instruction
gives the masked result for every count. The low five bits rule itself is the
MIPS architecture's. No count above 31 is claimed for play.
"""
from argparse import ArgumentParser
import re
from pathlib import Path

from unicorn.mips_const import UC_MIPS_REG_0

from engine_contracts import Probe
from layout import read_rom, require, rows

SLLV, SRAV, ANDI = 4, 7, 12
# Unit, shift instruction and the C operator it stands for.
SITES = {
    "wess_initialize_track": (0x8007EA8C, SLLV),
    "wess_update_track_params": (0x80080C78, SLLV),
    "wess_write_track_params": (0x80082CBC, SLLV),
    "inventory_menu": (0x800738E4, SRAV),
}
VALUES = 1, 0x80000000, 0x7FFFFFFF, 0xA5C30F96, 0xFFFFFFFF
BEFORE = 12         # instructions searched for a mask of the count


def expected(kind, value, count):
    count &= 31
    if kind == SLLV:
        return value << count & 0xFFFFFFFF
    return (value - (value >> 31 << 32) >> count) & 0xFFFFFFFF


def site(p, pc, kind):
    ins = p.get(pc)
    count, value, result = ins >> 21 & 31, ins >> 16 & 31, ins >> 11 & 31
    require(ins >> 26 == 0 and ins & 0x7FF == kind, ("not a bare variable shift", hex(pc)))
    for at in range(pc - 4 * BEFORE, pc, 4):
        near = p.get(at)
        require(not (near >> 26 == ANDI and near >> 16 & 31 == count), ("masked count", hex(at)))
    for number in range(256):
        for start in VALUES:
            p.reg(UC_MIPS_REG_0 + value, start)
            p.reg(UC_MIPS_REG_0 + count, number)
            p.run(pc, end=pc + 4)
            require(p.reg(UC_MIPS_REG_0 + result) & 0xFFFFFFFF == expected(kind, start, number),
                    ("shift result", hex(pc), hex(start), number))
    return 256 * len(VALUES)


def main(rom):
    uses = {p.stem: len(re.findall(r"\bTARGET_SHIFT_COUNT\s*\(", p.read_text()))
            for p in Path("src").rglob("*.c")}
    require({unit: n for unit, n in uses.items() if n} == dict.fromkeys(SITES, 1), "one use in each reviewed unit")
    extents = {}
    for r in rows("config/functions.tsv"):
        if r["unit"] in SITES:
            extents.setdefault(r["unit"], []).append((int(r["start"], 16), int(r["end"], 16)))
    p, total = Probe(rom), 0
    for unit, (pc, kind) in SITES.items():
        require(any(start <= pc < end for start, end in extents[unit]), ("site outside its unit", unit))
        total += site(p, pc, kind)
    print(f"Four bare shifts, {total} value and count pairs passed")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    main(read_rom(parser.parse_args().rom))
