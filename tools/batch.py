"""Reproduce Task 2 queue experiments without promoting unreviewed output."""

import argparse
import re
import subprocess
import sys
from collections import Counter
from multiprocessing import Pool
from pathlib import Path

import native
from draft import export
from layout import OUT, read_rom, layout, rows, require
from tune import distance

ROOT = OUT / "batch"


def generate(item):
    from m2c.main import decompile_for_browser

    folder, name, source = item
    result = decompile_for_browser(
        source, "", ["-t", "mips-gcc-c", "--valid-syntax", "--knr"]
    )
    (folder / "draft.c").write_text(result.output)
    return result.returncode


TYPES = """typedef signed char s8;
typedef unsigned char u8;
typedef short s16;
typedef unsigned short u16;
typedef int s32;
typedef unsigned int u32;
typedef long long s64;
typedef unsigned long long u64;
typedef float f32;
typedef double f64;
"""


def expand(text):
    """Only model typed loads and stores. Never compile placeholder instruction macros."""
    ops = set(re.findall(r"\bM2C_\w+", text))
    if ops - {
        "M2C_FIELD",
        "M2C_UNK",
        "M2C_UNK8",
        "M2C_UNK16",
        "M2C_UNK32",
        "M2C_UNK64",
    }:
        return None
    return (
        TYPES
        + "#define M2C_FIELD(base,type,off) (*(type)((s8 *)(base)+(off)))\n"
        + re.sub(r"\bM2C_UNK(8|16|32|64)?\b", lambda m: "s" + (m[1] or "32"), text)
    )


PROFILES = ("gcc2", "ido2", "gcc3", "ptr_gcc2", "ptr_ido2", "sym_gcc2", "sym_ido2")


def symbolize(text):
    """Test a linker symbol in place of an absolute RAM pointer. Avoid integer masks."""
    pattern = r"(\(\s*(?:void|[su](?:8|16|32|64)|f32|f64)\s*\*+\s*\)\s*)0x(80[0-3][\da-fA-F]{5})\b"
    targets = set()

    def sub(match):
        targets.add(match[2])
        return match[1] + "addr_" + match[2]

    body = re.sub(pattern, sub, text)
    header = "".join(f"extern char addr_{x}[];\n" for x in sorted(targets))
    links = "".join(f"addr_{x} = 0x{x};\n" for x in sorted(targets))
    return header + body, links


def attempt(job):
    folder, name, goal, rc = job
    if rc:
        return ["m2c_error"] + ["-"] * len(PROFILES)
    code = expand((folder / "draft.c").read_text())
    if code is None:
        return ["unsupported"] + ["-"] * len(PROFILES)
    native.OUT = folder
    path = folder / "trial.c"
    path.write_text(code)
    address = int(name[5:], 16)
    labels = set(re.findall(r"\bfunc_([0-9A-Fa-f]{8})\b", code)) - {name[5:]}
    symbols = "".join(f"func_{x} = 0x{x};\n" for x in sorted(labels))
    results = []
    with (folder / "log").open("w") as errors:

        def quiet(*args):
            subprocess.run(args, check=True, stderr=errors, stdout=errors, timeout=15)

        native.run = quiet
        # m2c sometimes expresses a pointer load through a single void pointer.
        fixed = code.replace("*(void *)", "*(void **)")
        named, links = symbolize(fixed)
        for profile in PROFILES:
            compiler = "ido" if "ido" in profile else "gcc"
            opt = "-O" + profile[-1]
            variant, extra = code, ""
            if profile.startswith("ptr"):
                if code == fixed:
                    results.append("-")
                    continue
                variant = fixed
            elif profile.startswith("sym"):
                if not links:
                    results.append("-")
                    continue
                variant, extra = named, links
            path.write_text(variant)
            try:
                if compiler == "ido":
                    # IDO has its own preprocessor.
                    body = path
                else:
                    body = dict(native.compile_unit("trial", opt, path))[name]
                data = native.link(name, body, address, symbols + extra, opt)
                results.append(str(distance(goal, data)))
            except (KeyError, ValueError, subprocess.SubprocessError) as error:
                print(error, file=errors)
                results.append("-")
    return [
        (
            "exact"
            if "0" in results
            else "compiled" if any(x != "-" for x in results) else "failed"
        ),
        *results,
    ]


def bucket(n):
    return (
        "16-64"
        if n <= 64
        else "68-128" if n <= 128 else "132-256" if n <= 256 else "260-512"
    )


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("rom")
    parser.add_argument("m2c", type=Path)
    parser.add_argument("-j", type=int, default=4)
    args = parser.parse_args()
    sys.path.insert(0, str(args.m2c.resolve()))
    rom = read_rom(args.rom)
    items = []
    manifest = rows("config/queue_task2.tsv")
    regions = {r.name: r for r in layout()[0]}
    require(
        len(manifest) == len({(r["scope"], r["entry"]) for r in manifest}) == 879,
        "queue snapshot",
    )
    for row in manifest:
        scope, addr = row["scope"], row["entry"]
        folder = ROOT / (scope + "_" + addr)
        folder.mkdir(parents=True, exist_ok=True)
        name = "func_" + addr
        asm = export(rom, scope, int(addr, 16), int(row["bytes"]), name)
        (folder / "input.s").write_text(asm)
        items.append((folder, name, asm))
    with Pool(args.j) as pool:
        results = pool.map(generate, items, chunksize=6)
        jobs = []
        for (folder, name, _), rc, row in zip(items, results, manifest):
            r = regions[row["scope"]]
            start = int(row["entry"], 16) - r.vma + r.start
            jobs.append((folder, name, rom[start : start + int(row["bytes"])], rc))
        scores = pool.map(attempt, jobs, chunksize=3)
    lines = ["scope\tentry\tbytes\tstatus\t" + "\t".join(PROFILES)]
    for row, score in zip(manifest, scores):
        lines.append("\t".join([row["scope"], row["entry"], row["bytes"], *score]))
    (ROOT / "scores.tsv").write_text("\n".join(lines) + "\n")
    for size in ["16-64", "68-128", "132-256", "260-512", "all"]:
        subset = [
            s
            for r, s in zip(manifest, scores)
            if size in ("all", bucket(int(r["bytes"])))
        ]
        print(
            size,
            len(subset),
            Counter(s[0] for s in subset),
            [sum(s[i] == "0" for s in subset) for i in range(1, len(PROFILES) + 1)],
        )


if __name__ == "__main__":
    main()
