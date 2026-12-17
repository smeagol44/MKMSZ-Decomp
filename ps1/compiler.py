"""Test decompals tools from tools/bootstrap.sh against eight PS1 actor leaves."""

import argparse
import hashlib
import subprocess
from pathlib import Path
from elftools.elf.elffile import ELFFile

START = 0x8004367C
END = 0x80043774
OFFSETS = [0, 24, 52, 84, 124, 148, 176, 208, 248]
OUT = Path("build/ps1")


def trial(args, flags, ref):
    asm, obj = OUT / "actor.s", OUT / "actor.o"
    subprocess.run(
        [
            *args.runner,
            args.cc1,
            "-quiet",
            "-mips1",
            "-mel",
            *flags.split(),
            "ps1/actor_probe.c",
            "-o",
            asm,
        ],
        check=True,
    )
    subprocess.run([args.assembler, "-EL", "-mips1", "-o", obj, asm], check=True)
    with obj.open("rb") as stream:
        elf = ELFFile(stream)
        code = elf.get_section_by_name(".text").data()
        if not elf.little_endian or elf.get_section_by_name(".rel.text"):
            raise ValueError("unexpected object")
        starts = sorted(
            s["st_value"]
            for s in elf.get_section_by_name(".symtab").iter_symbols()
            if s.name.startswith("actor_") and s["st_info"]["type"] == "STT_FUNC"
        )
    if len(starts) != 8:
        raise ValueError(starts)
    matches = []
    for i, start in enumerate(starts):
        body = code[start : (starts + [len(code)])[i + 1]]
        if i == 7:
            body = body[: body.index(bytes.fromhex("0800e003")) + 8]
        if body == ref[OFFSETS[i] : OFFSETS[i + 1]]:
            matches.append(f"{START+OFFSETS[i]:08X}")
    print(flags, len(matches), *matches)
    if flags == "-O2" and matches != ["8004367C", "80043694", "800436F8", "80043710"]:
        raise ValueError("GCC 2.7.2 baseline changed")
    if len(matches) == 8 and code[: len(ref)] == ref:
        (OUT / "actor.exact.o").write_bytes(obj.read_bytes())


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("--cc1", default=".toolchain/cc1")
    p.add_argument("--assembler", default=".toolchain/as")
    p.add_argument("--runner", nargs=1, default=[])
    args = p.parse_args()
    raw = (OUT / "boot.rebuilt").read_bytes()
    if (
        hashlib.sha256(raw).hexdigest()
        != "45a937ac7785af328ae90cba37924b7b7c423ef01c28c116f193e1c1c0d0f1cd"
    ):
        raise ValueError("wrong EXE")
    for opt in (
        "-O1",
        "-O2",
        "-O3",
        "-O2 -fno-schedule-insns",
        "-O2 -fno-schedule-insns2",
        "-O2 -fno-schedule-insns -fno-schedule-insns2",
        "-O2 -g",
        "-O2 -fno-delayed-branch",
    ):
        trial(args, opt, raw[START - 0x8000F800 : END - 0x8000F800])
