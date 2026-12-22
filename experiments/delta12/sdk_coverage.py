#!/usr/bin/env python3
"""Which of the game's public libultra entries does each candidate provide?

Reads the game's SDK inventory (config/sdk.tsv and config/sdk_external.tsv),
then looks for a C or C++ definition of each public os* name in:
  * ultramodern (N64ModernRuntime/ultramodern/src)
  * librecomp's *_recomp wrappers (N64ModernRuntime/librecomp/src), which take
    recompiled guest registers and so cannot serve source-level C callers
  * libultraship (src/libultraship/libultra)
  * the Delta X compatibility layer (experiments/delta10/compat/services.tsv)

A definition is a line that starts a function body for that exact name,
ignoring the recomp RDRAM argument macros. This is a source census, not a
behaviour check: an entry that exists can still differ from the console.

  python3 experiments/delta12/sdk_coverage.py --ultramodern PATH --libultraship PATH [--tsv out]
"""
import argparse
import csv
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


def game_entries():
    names = set()
    for path in (ROOT / "config/sdk.tsv", ROOT / "config/sdk_external.tsv"):
        with path.open() as f:
            for row in csv.DictReader(f, delimiter="\t"):
                names.add(row["name"])
    return sorted(n for n in names if n.startswith("os"))


def definitions(directory):
    found = set()
    if directory is None or not directory.exists():
        return None
    pattern = re.compile(r"^\s*(?:extern\s+\"C\"\s+)?[\w\s\*]*?\b(os\w+)\s*\(([^;]*)$")
    for path in directory.rglob("*"):
        if path.suffix not in (".c", ".cpp", ".cc"):
            continue
        lines = path.read_text(errors="replace").splitlines()
        for i, line in enumerate(lines):
            m = pattern.match(line)
            if not m:
                continue
            tail = " ".join(lines[i:i + 3])
            if "{" in tail.split(";")[0]:
                found.add(m[1])
    return found


def recomp_wrappers(directory):
    """librecomp's <name>_recomp entry points take guest registers, not C arguments."""
    if directory is None or not directory.exists():
        return None
    found = set()
    for path in directory.rglob("*.cpp"):
        found.update(re.findall(r"\b(os\w+)_recomp\s*\(", path.read_text(errors="replace")))
    return found


def compat_layer():
    out = set()
    with (ROOT / "experiments/delta10/compat/services.tsv").open() as f:
        for row in csv.DictReader(f, delimiter="\t"):
            out.add(row["symbol"])
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--ultramodern", type=Path)
    ap.add_argument("--libultraship", type=Path)
    ap.add_argument("--tsv", type=Path)
    args = ap.parse_args()
    names = game_entries()
    um = definitions(args.ultramodern / "ultramodern/src" if args.ultramodern else None)
    lus = definitions(args.libultraship / "src/libultraship/libultra" if args.libultraship else None)
    rc = recomp_wrappers(args.ultramodern / "librecomp/src" if args.ultramodern else None)
    dx = compat_layer()

    def mark(found, n):
        return "-" if found is None else ("yes" if n in found else "no")

    rows = [(n, mark(um, n), mark(rc, n), mark(lus, n), mark(dx, n)) for n in names]
    totals = [sum(r[i] == "yes" for r in rows) for i in (1, 2, 3, 4)]
    if args.tsv:
        with args.tsv.open("w") as f:
            f.write("name\tultramodern\tlibrecomp_recomp_abi\tlibultraship\tdelta10_compat\n")
            for r in rows:
                f.write("\t".join(r) + "\n")
    print(f"{len(names)} public os* entries in the game")
    print(f"ultramodern {totals[0]}, librecomp (recomp ABI) {totals[1]}, "
          f"libultraship {totals[2]}, Delta X compat {totals[3]}")
    for r in rows:
        print("\t".join(r))


if __name__ == "__main__":
    main()
