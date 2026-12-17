"""Generate editable MIPS assembly and build a flat PS-X EXE with LLVM."""

import re
import struct
import subprocess
import sys
from pathlib import Path

import rabbitizer
from elftools.elf.elffile import ELFFile

BASE = 0x80010000
ENTRY = 0x80090E70


def decode(w, pc):
    # Restrict speculative decoding to game, startup and SDK vicinity.
    if 0x80015EC0 <= pc < 0x800A4000:
        op = w >> 26
        ins = rabbitizer.Instruction(w, pc)
        if op in (2, 3):
            return ("jal" if op == 3 else "j") + f" 0x{(w & 0x3ffffff)*4:x}"
        if ins.isValid() and (op in (*range(16), *range(32, 39), 40, 41, 42, 43, 46)):
            if op == 0 and (w & 63) not in (
                0,
                2,
                3,
                4,
                6,
                7,
                8,
                9,
                16,
                17,
                18,
                19,
                24,
                25,
                *range(32, 40),
                42,
                43,
            ):
                return None
            if op == 1 and (w >> 16 & 31) not in (0, 1, 16, 17):
                return None
            line = ins.disassemble().split("#")[0].strip()
            if op in (1, 4, 5, 6, 7):
                off = ((w & 65535) ^ 32768) - 32768
                line = re.sub(r"\. \+ 4.*", str(off * 4), line)
            if line and not line.startswith("."):
                return line
    return None


def generate(raw, source):
    count = 0
    with source.open("w") as out:
        print(".text\n.set noreorder\n.set noat\n.set nomacro", file=out)
        for i, (w,) in enumerate(struct.iter_unpack("<I", raw)):
            pc = BASE + i * 4 - 2048
            if pc == ENTRY:
                print("entry:", file=out)
            line = decode(w, pc)
            count += line is not None
            address = f"{pc:08X}" if pc >= BASE else f"header+{4*i:03X}"
            print(f'  {line or f".word 0x{w:08x}"}  # {address}', file=out)
    print(count, "mnemonic lines of", len(raw) // 4, "file words")


def assemble(source):
    obj = source.with_suffix(".o")
    subprocess.run(
        [
            sys.executable,
            "-m",
            "ziglang",
            "cc",
            "-target",
            "mipsel-freestanding-none",
            "-march=mips1",
            "-mno-abicalls",
            "-fno-pic",
            "-c",
            str(source),
            "-o",
            str(obj),
        ],
        check=True,
    )
    with obj.open("rb") as stream:
        elf = ELFFile(stream)
        if elf.get_section_by_name(".rel.text") or elf.get_section_by_name(".rela.text"):
            raise ValueError("unresolved relocations")
        return elf.get_section_by_name(".text").data()


if __name__ == "__main__":
    source = Path(sys.argv[1])
    source.with_suffix(".rebuilt").write_bytes(assemble(source))
