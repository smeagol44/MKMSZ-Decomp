"""Export a bounded original function for an external m2c checkout."""
import argparse
import struct
import subprocess
import sys
from pathlib import Path

import rabbitizer as rz

from layout import OUT, layout, read_rom, require


def export(rom, scope, pc, size, name):
    region, = [r for r in layout()[0] if r.role == "cpu" and r.name == scope]
    off = region.start + pc - region.vma
    require(size > 0 and pc % 4 == size % 4 == 0 and region.start <= off < off+size <= region.end,
            "outside selected text")
    lines = ["glabel "+name]
    labels = set()
    body = []
    for i in range(0, size, 4):
        w, = struct.unpack_from(">I", rom, off+i)
        ins = rz.Instruction(w, pc+i)
        target = None
        if ins.isBranch():
            target = pc+i+4+struct.unpack(">h", rom[off+i+2:off+i+4])[0]*4
        elif w >> 26 == 2:
            target = 0x80000000 | ((w & 0x3FFFFFF) << 2)
        if target is not None and pc <= target < pc+size:
            labels.add(target)
            body.append(ins.disassemble(f".L{target:X}"))
        else:
            body.append(ins.disassemble())
    for i, op in enumerate(body):
        if pc+4*i in labels:
            lines.append(f".L{pc+4*i:X}:")
        lines.append("    "+op)
    return "\n".join(lines)+"\n"


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("rom")
    p.add_argument("m2c", type=Path)
    p.add_argument("scope")
    p.add_argument("address", type=lambda x: int(x, 0))
    p.add_argument("size", type=lambda x: int(x, 0))
    p.add_argument("--compiler", choices=("gcc", "ido"), default="gcc")
    args = p.parse_args()
    name = f"func_{args.address:X}"
    path = OUT/(name+".s")
    OUT.mkdir(exist_ok=True)
    path.write_text(export(read_rom(args.rom), args.scope, args.address, args.size, name))
    subprocess.run([sys.executable, args.m2c/"m2c.py", "-t", f"mips-{args.compiler}-c", path],
                   check=True)
