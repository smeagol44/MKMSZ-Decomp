#!/usr/bin/env python3
"""Check who may depend on whom: absolute-zero/ on byward/, and nothing else.

    python3 tools/boundaries.py

1. byward/ is complete without the rest of the repository. Every quoted
   include lies inside it, and no line outside a comment names the game, one of
   its matched functions or an address in its memory.
2. absolute-zero/ uses the engine through <byward/...> headers and
   byward/cmake. The layout tools also compile the engine's execution/ and
   audio/ sources, with instrumentation, and the lifter is a program of its own.
3. The console build knows neither: src/, asm/, config/, ps1/ and the Makefile.

docs/architecture.md gives the reasons. Prints each breach and exits with 1."""
import csv
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
CODE = {".c", ".h", ".cpp", ".inc", ".py", ".cmake", ".txt", ".tsv", ".ld", ".mk", ".s", ".S", ".json", ".toml"}
GAME = re.compile(r"mkmsz|sub-?zero|absolute.?zero|\baurora|\btemple\b|\bcampaign\b|\bnative/", re.I)
# RAM as the CPU sees it, above the first 64 KB. The engine's tests make up their own.
ADDRESS = re.compile(r"\b(?:0x)?80(?:0[1-9A-F]|[1-7][0-9A-F])[0-9A-F]{4}u?\b", re.I)
INCLUDE = re.compile(r'^\s*#\s*include\s+(?:"([^"]+)"|<(byward/[^>]+)>)', re.M)
NUMBERS = {"0x80deb1fe"}  # of SHA-256


def tracked(folder, root=ROOT):
    out = subprocess.run(["git", "ls-files", "-z", "--cached", "--others", "--exclude-standard", "--", folder],
                         cwd=root, capture_output=True, text=True, check=True).stdout
    return [root / name for name in sorted(out.split("\0")) if name and (root / name).is_file()]


def bare(path, text):
    """The text without comments, line for line."""
    if path.suffix in {".c", ".h", ".cpp", ".inc", ".ld"}:
        return re.sub(r"/\*.*?\*/|//[^\n]*", lambda m: "\n" * m[0].count("\n"), text, flags=re.S)
    if path.suffix == ".py":
        text = re.sub(r'""".*?"""', lambda m: "\n" * m[0].count("\n"), text, flags=re.S)
    return re.sub(r"(?m)(?:^|(?<=\s))#(?!\s*include\b)[^\n]*", "", text)


def functions(root=ROOT):
    """Names of the game's functions. The engine follows Midway's driver
    closely, so its own wess_* functions share names with some."""
    with (root / "config/functions.tsv").open(encoding="utf-8") as f:
        names = {r["name"] for r in csv.DictReader(f, delimiter="\t")}
    return {n for n in names if len(n) > 8 and "_" in n.strip("_") and not n.startswith("wess_")}


def breaches(root=ROOT):
    found = []

    def report(path, text, at, what):
        found.append(f"{path.relative_to(root)}:{text.count(chr(10), 0, at) + 1}: {what}")

    engine, names = root / "byward", functions(root)
    headers = engine / "include"
    for path in tracked("byward", root):
        if path.suffix not in CODE:
            continue
        raw = path.read_text(encoding="utf-8")
        text = bare(path, raw)
        for m in INCLUDE.finditer(text):
            if m[1] and not (path.parent / m[1]).resolve().is_relative_to(engine):
                report(path, text, m.start(), f"includes {m[1]} from outside the engine")
            if m[2] and not (headers / m[2]).is_file():
                report(path, text, m.start(), f"no public header {m[2]}")
        if path.is_relative_to(engine / "tests/lift_fixture"):
            continue  # a matching tree in miniature
        for m in GAME.finditer(text):
            report(path, text, m.start(), f"names the game: {m[0]}")
        for m in ADDRESS.finditer(text):
            if m[0].lower() not in NUMBERS and not path.is_relative_to(engine / "tests"):
                report(path, text, m.start(), f"an address of the game: {m[0]}")
        for m in re.finditer(r"\b[A-Za-z_]\w+", text):
            if m[0] in names:
                report(path, text, m.start(), f"a function of the game: {m[0]}")
    for path in tracked("absolute-zero", root):
        if path.suffix not in CODE:
            continue
        text = bare(path, path.read_text(encoding="utf-8"))
        for m in INCLUDE.finditer(text):
            if m[2] and not (headers / m[2]).is_file():
                report(path, text, m.start(), f"no public header {m[2]}")
            if m[1] and "byward/" in m[1]:
                report(path, text, m.start(), "reaches into the engine instead of <byward/...>")
        layouts = path.is_relative_to(root / "absolute-zero/lift/derive")
        for m in re.finditer(r"byward/(audio|render|platform|simulation|tests)/", text):
            if layouts and m[1] == "audio":
                continue
            report(path, text, m.start(), f"uses {m[0]} instead of the engine's interface")
    for folder in ("src", "asm", "config", "ps1", "Makefile"):
        for path in tracked(folder, root):
            if path.suffix not in CODE and path.name != "Makefile":
                continue
            text = path.read_text(encoding="utf-8", errors="replace")
            for m in re.finditer(r"\bbyward/|\babsolute-zero/", text):
                report(path, text, m.start(), f"the console build names {m[0]}")
    return found


if __name__ == "__main__":
    problems = breaches()
    print("\n".join(problems) or "Boundaries hold: absolute-zero -> byward, console build -> neither")
    sys.exit(bool(problems))
