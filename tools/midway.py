"""Optional read-only MKT comparison. No external names or code enter the build."""

import argparse
import struct
from collections import Counter
from pathlib import Path

from census import unpack
from layout import DELTA, digest, read_rom, require, rows


def shape(w):
    if w >> 26 == 3:
        return "call"
    # Both forms copy a register with a zero second operand.
    if w >> 26 == 0 and (w >> 16 & 31) == 0 and w & 63 == 37:
        return (w & ~63) | 33
    return w


def check(rom, mkt):
    require(
        digest(mkt)
        == "30efdbe266dda8b8b12652a8d0a71b3b4bfec88bdf11ed12c219f5c4e1eaf7bb",
        "expected NMKE Rev 2 z64",
    )
    for a, b, n in [(0x98F40, 0xA0740, 0xE20), (0xAA0D0, 0xFA330, 0x2C0)]:
        require(rom[a : a + n] == mkt[b : b + n], "audio disagreement")
    for offset, count in [(0xA1F60, 32), (0xA27D4, 15)]:
        table = list(struct.iter_unpack(">6I", mkt[offset : offset + 24 * count]))
        for start, end, base, limit, bss, stop in table:
            require(
                start < end <= len(mkt)
                and end - start == (bss or limit) - base
                and stop == (limit if bss else 0),
                "MKT overlay extent",
            )
        if offset == 0xA1F60:
            require(table[25] == table[26], "duplicate overlay")
    code = unpack(mkt, 0x1000, 0x9F260, 0x80001000)
    index = {}
    called = {
        0x80000000 | ((w & 0x3FFFFFF) << 2) for w in code.values() if w >> 26 == 3
    }
    for pc, w in code.items():
        index.setdefault(shape(w), []).append(pc)
    for row in rows("config/context.tsv"):
        pc, n = int(row["start"], 16), int(row["size"])
        source = rom[pc - DELTA : pc - DELTA + n]
        require(digest(source) == row["sha256"], row["name"])
        words = [w for w, in struct.iter_unpack(">I", source)]
        candidates = [
            a
            for a in index[shape(words[0])]
            if a in called
            and all(
                shape(code.get(a + 4 * i, -1)) == shape(w) for i, w in enumerate(words)
            )
        ]
        require(len(candidates) == 1, (row["name"], candidates))
        dest = candidates[0]
        diffs = Counter(
            "call" if w >> 26 == 3 else "move"
            for i, w in enumerate(words)
            if w != code[dest + 4 * i]
        )
        sites = [
            f"{a:08X}"
            for a, w in code.items()
            if w == 0x0C000000 | ((dest & 0xFFFFFFF) >> 2)
        ]
        print(
            row["name"], f"{pc:08X}", f"{dest:08X}", dict(diffs), len(sites), sites[:3]
        )


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("rom")
    p.add_argument("mkt")
    args = p.parse_args()
    check(read_rom(args.rom), Path(args.mkt).read_bytes())
