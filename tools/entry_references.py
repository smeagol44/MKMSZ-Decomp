"""Find maintained functions that nothing in the stock image refers to.

A reference is a jump, a stored address word or a LUI pair that forms the exact
start of a function. The scan covers the resident image and all eight overlay
files, code and data alike. An overlay sees its own addresses, and a resident
reference to an overlay address counts for every overlay with a function there.

  none      no reference from outside the function itself
  unused    referenced only by functions that are themselves none or unused

Everything else is counted as reached. That is an upper bound: a pointer in a
table that no code reads still counts, and so does code after a call that never
returns. The opposite error is possible only for an address that the program
computes in another way, so both classes mean "no recognized reference", not a
proof that the console can never run the code.

  entry_references.py ROM [--write | --check] [--show START ...]
"""

import argparse
import struct
from collections import defaultdict
from pathlib import Path

from layout import BASE, DELTA, read_rom, require, rows

TABLE = Path("docs/campaigns/sigma/sigma8/unreferenced.tsv")
RESIDENT = 0x1000, 0xB4FC0  # startup, code and initialized data
LUI, ADDIU, ORI, J, JAL = 15, 9, 13, 2, 3
WINDOW = 48                 # instructions between LUI and its low half


def images(rom):
    """(scope, first address, words) for the resident image and each overlay file."""
    out = [("global", RESIDENT[0] + DELTA, rom[slice(*RESIDENT)])]
    files = {int(r["id"], 16): r for r in rows("config/files.tsv")}
    for r in rows("config/overlays.tsv"):
        f = files[int(r["id"], 16)]
        out.append((r["scope"], BASE, rom[int(f["start"], 16):int(f["end"], 16)]))
    return [(s, a, struct.unpack(f">{len(d) // 4}I", d[:len(d) & ~3])) for s, a, d in out]


def scan(rom):
    """{(scope, start): {(scope, holder start or None, kind)}}"""
    starts, holders = defaultdict(set), defaultdict(dict)
    for r in rows("config/functions.tsv"):
        first, end = int(r["start"], 16), int(r["end"], 16)
        starts[r["scope"]].add(first)
        for a in range(first, end, 4):
            holders[r["scope"]][a] = first
    overlays = [s for s in starts if s != "global"]
    found = defaultdict(set)
    for scope, base, words in images(rom):
        high = {}
        for i, w in enumerate(words):
            here = holders[scope].get(base + 4 * i)
            op, rs, rt, low = w >> 26, w >> 21 & 31, w >> 16 & 31, w & 0xFFFF
            hits = [(w, "word")] if here is None else []
            if op in (J, JAL):
                hits.append((0x80000000 | (w & 0x3FFFFFF) << 2, "jump"))
            if op == LUI:
                high[rt] = i, low << 16
            elif op in (ADDIU, ORI) and rs in high and i - high[rs][0] < WINDOW:
                signed = low - 0x10000 if op == ADDIU and low & 0x8000 else low
                hits.append((high[rs][1] + signed & 0xFFFFFFFF, "pair"))
            for value, kind in hits:
                scopes = ["global"] if value < BASE else overlays if scope == "global" else [scope]
                for s in scopes:
                    if value in starts[s] and (s, value) != (scope, here):
                        found[s, value].add((scope, here, kind))
    return starts, found


def classify(starts, found):
    every = {(s, a) for s in starts for a in starts[s]}
    reached = {k for k in every if any(h is None for _, h, _ in found[k])}
    grew = True
    while grew:
        more = {k for k in every - reached if any((s, h) in reached for s, h, _ in found[k])}
        reached |= more
        grew = bool(more)
    return {k: "none" if not found[k] else "unused" for k in every - reached}


def table(rom):
    starts, found = scan(rom)
    require(len(found) > 2000, "too few references recognized")
    names = {(r["scope"], int(r["start"], 16)): r["name"] for r in rows("config/functions.tsv")}
    lines = ["scope\tstart\tname\tclass\tfrom"]
    for (scope, start), kind in sorted(classify(starts, found).items(), key=lambda x: (x[0][0] != "global", x[0])):
        users = sorted({names[s, h] for s, h, _ in found[scope, start]})
        lines.append(f"{scope}\t{start:08X}\t{names[scope, start]}\t{kind}\t{' '.join(users) or '-'}")
    return "\n".join(lines) + "\n"


def main():
    p = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    p.add_argument("rom", type=Path)
    p.add_argument("--write", action="store_true")
    p.add_argument("--check", action="store_true")
    p.add_argument("--show", nargs="*", default=[])
    a = p.parse_args()
    rom = read_rom(a.rom)
    for want in a.show:
        _, found = scan(rom)
        for (scope, start), users in found.items():
            if start == int(want, 16):
                print(scope, want, sorted((s, f"{h:08X}" if h else "data", k) for s, h, k in users))
    text = table(rom)
    if a.write:
        TABLE.parent.mkdir(parents=True, exist_ok=True)
        TABLE.write_text(text)
    if a.check:
        require(TABLE.read_text() == text, f"stale {TABLE}, run with --write")
    kinds = [l.split("\t")[3] for l in text.splitlines()[1:]]
    print(f"{kinds.count('none')} functions without a recognized reference, {kinds.count('unused')} used only by those")


if __name__ == "__main__":
    main()
