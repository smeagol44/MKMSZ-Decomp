#!/usr/bin/env python3
"""Compile the game's display-list emitters with framegen.c and run it.

Units are copied through the host profile of tools/native_readiness.py
(register bindings and barriers removed, layout assertions neutralized)
into the build directory. Nothing in src/ changes. Game data symbols are
placed at their N64 addresses with a generated linker script, so the
program must run as i386 with RDRAM mapped at 0x80000000.

  python3 experiments/delta12/frame/build.py --out build/delta12/frame [--rom ROM]
"""
import argparse
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "tools"))
import native_readiness  # noqa: E402

UNITS = [
    "render/draw_start", "render/draw_nodes", "render/draw_buckets", "render/display_lists",
    "render/display_events", "libultra/gu/guMtxIdentF", "libultra/gu/guMtxIdent",
    "libultra/gu/guMtxF2L", "libultra/gu/guFrustumF",
]
# GCC 2.7.2 emits external bodies for the two __inline__ helpers (gnu89 rules).
FLAGS = ["-m32", "-O1", "-std=gnu89", "-fgnu89-inline", "-fno-strict-aliasing", "-fno-pie",
         "-fno-stack-protector", "-w"]
# Callees of functions that share a file with a display emitter. The generator
# never calls them, so they only need an address for the link.
UNREACHED = {"audio_next_task", "display_start_sp_task"}
ADDRESS = re.compile(r"^(?:field|D)_([0-9A-F]{8})$")


def symbols_ld():
    out = {}
    for line in (ROOT / "config/symbols.ld").read_text().splitlines():
        m = re.match(r"\s*(\w+)\s*=\s*0x([0-9A-Fa-f]+)\s*;", line)
        if m:
            out[m[1]] = int(m[2], 16)
    return out


def run(cmd, **kw):
    return subprocess.run(cmd, check=True, text=True, capture_output=True, **kw)


def build(out, cc="gcc"):
    hp = out / "hp"
    for unit in UNITS:
        src = ROOT / "src/n64/resident" / f"{unit}.c"
        text, _ = native_readiness.host_profile(src.read_text())
        dst = hp / f"{Path(unit).name}.c"
        dst.parent.mkdir(parents=True, exist_ok=True)
        dst.write_text(text)
    include = hp / "include"
    include.mkdir(exist_ok=True)
    for header in (ROOT / "src/n64/include").glob("*.h"):
        text, _ = native_readiness.host_profile(header.read_text())
        (include / header.name).write_text(text)
    objects = []
    for unit in UNITS:
        name = Path(unit).name
        obj = out / f"{name}.o"
        run([cc, *FLAGS, "-I", str(include), "-c", str(hp / f"{name}.c"), "-o", str(obj)])
        objects.append(obj)
    driver = out / "framegen.o"
    run([cc, "-m32", "-O1", "-std=gnu11", "-fno-pie", "-Wall", "-Wno-unused-result", "-c",
         str(Path(__file__).with_name("framegen.c")), "-o", str(driver)])
    objects.append(driver)

    defined = set()
    undefined = set()
    for obj in objects:
        for line in run(["nm", str(obj)]).stdout.splitlines():
            parts = line.split()
            if len(parts) == 2 and parts[0] == "U" and obj != driver:
                undefined.add(parts[1])
            elif len(parts) == 3 and parts[1] in "TDBRC":
                defined.add(parts[2])
    # The driver declares the game data it seeds; place those too.
    for line in run(["nm", "-u", str(driver)]).stdout.split():
        if ADDRESS.match(line) or line in ("textures", "texture_ptr"):
            undefined.add(line)
    named = symbols_ld()
    script, missing = [], []
    for sym in sorted(undefined - defined):
        m = ADDRESS.match(sym)
        if m:
            script.append(f"{sym} = 0x{m[1]};")
        elif sym in named:
            script.append(f"{sym} = 0x{named[sym]:08X};")
        elif sym in UNREACHED:
            script.append(f"{sym} = 0;")
        elif not sym.startswith("_"):
            missing.append(sym)
    if missing:
        raise SystemExit(f"unresolved: {missing}")
    (out / "game_symbols.ld").write_text("\n".join(script) + "\n")
    exe = out / "framegen"
    run([cc, "-m32", "-static", "-no-pie", *map(str, objects),
         f"-Wl,{out / 'game_symbols.ld'}", "-o", str(exe)])
    return exe, len(script)


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--out", type=Path, default=ROOT / "build/delta12/frame")
    ap.add_argument("--rom", type=Path)
    ap.add_argument("--cc", default="gcc")
    args = ap.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    exe, nsym = build(args.out, args.cc)
    cmd = [str(exe), "--out", str(args.out / "rdram.bin"), "--task", str(args.out / "task.txt")]
    if args.rom:
        cmd += ["--rom", str(args.rom)]
    print(f"{len(UNITS)} game units, {nsym} placed symbols")
    print(run(cmd).stdout, end="")


if __name__ == "__main__":
    main()
