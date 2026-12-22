#!/usr/bin/env python3
"""Walk a graphics task in a word-swapped RDRAM image and count its commands.

Follows G_DL calls and branches (F3DEX 1.x numbering, used by F3DLX.Rej)
and stops at G_ENDDL. Prints the command stream and a JSON census.

  python3 experiments/delta12/frame/census.py build/delta12/frame
"""
import argparse
import json
import struct
from pathlib import Path

# F3DEX 1.x immediate and DMA commands, then RDP commands (gbi.h, F3DEX_GBI).
NAMES = {
    0x00: "G_SPNOOP", 0x01: "G_MTX", 0x03: "G_MOVEMEM", 0x04: "G_VTX", 0x06: "G_DL",
    0xAF: "G_LOAD_UCODE", 0xB0: "G_BRANCH_Z", 0xB1: "G_TRI2", 0xB2: "G_MODIFYVTX",
    0xB3: "G_RDPHALF_2", 0xB4: "G_RDPHALF_1", 0xB5: "G_QUAD", 0xB6: "G_CLEARGEOMETRYMODE",
    0xB7: "G_SETGEOMETRYMODE", 0xB8: "G_ENDDL", 0xB9: "G_SETOTHERMODE_L",
    0xBA: "G_SETOTHERMODE_H", 0xBB: "G_TEXTURE", 0xBC: "G_MOVEWORD", 0xBD: "G_POPMTX",
    0xBE: "G_CULLDL", 0xBF: "G_TRI1", 0xC0: "G_NOOP",
    0xE4: "G_TEXRECT", 0xE5: "G_TEXRECTFLIP", 0xE6: "G_RDPLOADSYNC", 0xE7: "G_RDPPIPESYNC",
    0xE8: "G_RDPTILESYNC", 0xE9: "G_RDPFULLSYNC", 0xEA: "G_SETKEYGB", 0xEB: "G_SETKEYR",
    0xEC: "G_SETCONVERT", 0xED: "G_SETSCISSOR", 0xEE: "G_SETPRIMDEPTH", 0xEF: "G_RDPSETOTHERMODE",
    0xF0: "G_LOADTLUT", 0xF2: "G_SETTILESIZE", 0xF3: "G_LOADBLOCK", 0xF4: "G_LOADTILE",
    0xF5: "G_SETTILE", 0xF6: "G_FILLRECT", 0xF7: "G_SETFILLCOLOR", 0xF8: "G_SETFOGCOLOR",
    0xF9: "G_SETBLENDCOLOR", 0xFA: "G_SETPRIMCOLOR", 0xFB: "G_SETENVCOLOR", 0xFC: "G_SETCOMBINE",
    0xFD: "G_SETTIMG", 0xFE: "G_SETZIMG", 0xFF: "G_SETCIMG",
}


def load(directory):
    ram = (directory / "rdram.bin").read_bytes()
    task = [int(x, 16) for x in (directory / "task.txt").read_text().split()]
    return ram, task


def word(ram, physical):
    return struct.unpack_from("<I", ram, physical)[0]


def walk(ram, start, segments=None, limit=100000):
    """Yield (address, depth, w0, w1). Segment 0 is physical (the game uses it)."""
    segments = dict(segments or {0: 0})
    stack, pc, out = [], start & 0x3FFFFF, []
    while len(out) < limit:
        w0, w1 = word(ram, pc), word(ram, pc + 4)
        out.append((pc, len(stack), w0, w1))
        op = w0 >> 24
        if op == 0xBC and (w0 & 0xFF) == 0x06:        # G_MW_SEGMENT
            segments[(w0 >> 10) & 0xF] = w1 & 0x3FFFFF
        if op == 0x06:
            target = segments.get((w1 >> 24) & 0xF, 0) + (w1 & 0xFFFFFF)
            if not (w0 >> 16) & 0xFF:                   # call, not branch
                stack.append(pc + 8)
            pc = target & 0x3FFFFF
            continue
        if op == 0xB8:
            if not stack:
                return out
            pc = stack.pop()
            continue
        pc += 8
    raise ValueError("no G_ENDDL")


def census(ram, task):
    stream = walk(ram, task[12])
    counts = {}
    for _, _, w0, _ in stream:
        name = NAMES.get(w0 >> 24, f"0x{w0 >> 24:02X}")
        counts[name] = counts.get(name, 0) + 1
    return stream, counts


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("directory", type=Path)
    ap.add_argument("--list", action="store_true")
    args = ap.parse_args()
    ram, task = load(args.directory)
    stream, counts = census(ram, task)
    if args.list:
        for pc, depth, w0, w1 in stream:
            print(f"{pc:06X} {'  ' * depth}{w0:08X} {w1:08X}  {NAMES.get(w0 >> 24, '?')}")
    print(json.dumps({"commands": len(stream), "kinds": len(counts),
                      "counts": dict(sorted(counts.items()))}, indent=1))


if __name__ == "__main__":
    main()
