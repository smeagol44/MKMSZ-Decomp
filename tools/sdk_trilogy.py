"""Are the older SDK forms special to this game? Look for them in N64 Mortal Kombat Trilogy.

Trilogy links another build of libultra, made with IDO, so whole routines do
not compare. Two of the revision differences are constants that survive any
compiler. Read only. Nothing from the other game enters the build.

    python3 tools/sdk_trilogy.py ROM TRILOGY_REV2
"""
import argparse
import struct
from pathlib import Path

from layout import digest, read_rom, require

TRILOGY = "30efdbe266dda8b8b12652a8d0a71b3b4bfec88bdf11ed12c219f5c4e1eaf7bb"
SP_STATUS, AI_BASE = (0xA404, 0x10), (0xA450, 0)
# (finding, {game: (first ROM byte, end)}, constants with their opcode, register the routine uses)
SITES = [
    ("audio buffer end tested as 0x2000 modulo 0x4000", dict(mkmsz=(0x8B100, 0x8B198), trilogy=(0x96600, 0x966A8)),
     [(0x0C, 0x3FFF), (0x09, 0x2000)], AI_BASE),
    ("SP interrupt acknowledged without clearing signal 3", dict(mkmsz=(0x96CE0, 0x96D00), trilogy=(0x98FB0, 0x98FD0)),
     [(0x09, 0x0008)], SP_STATUS),
]


def uses(words, constants, register):
    """All constants load or mask in the range, and one store reaches the register."""
    immediates = {(w >> 26, w & 0xFFFF) for w in words}
    high = {w >> 16 & 31 for w in words if w >> 26 == 0x0F and w & 0xFFFF == register[0]}
    stored = any(w >> 26 == 0x2B and w & 0xFFFF == register[1] and w >> 21 & 31 in high for w in words)
    return stored and set(constants) <= immediates


def check(images):
    for finding, places, constants, register in SITES:
        for game, (start, end) in places.items():
            words = struct.unpack_from(f">{(end - start) // 4}I", images[game], start)
            require(uses(words, constants, register), f"{game}: {finding}")
        print(finding, *(f"{game} {start:X}" for game, (start, _) in places.items()), sep=" · ")


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    p.add_argument("rom")
    p.add_argument("trilogy", type=Path)
    args = p.parse_args()
    other = args.trilogy.read_bytes()
    require(digest(other) == TRILOGY, "expected Mortal Kombat Trilogy USA Rev 2 as z64")
    check(dict(mkmsz=read_rom(args.rom), trilogy=other))
