"""Find register and empty-assembly constraints that a unit no longer needs.

Diagnostic only. It edits private copies and never src/. For every maintained
unit with constraints it tries, in this order:

  plain   remove every constraint
  braces  the same, with do { } while (0) macro bodies reduced to blocks
  greedy  remove one constraint at a time, keeping each removal that is exact,
          on both spellings. Keep the one that sheds more.

GCC 2.7.2 emits loop notes for do { } while (0). flow.c weights register
references by loop depth, so the wrapper alone can reorder global allocation.
Exact means every peer in the unit still matches the stock words.

Exact is not enough to remove a constraint. One classified State in
docs/register-constraints.md records an input that the N64 process inherits.
Without it the C reads an indeterminate local, and only this compiler makes the
result look right. The report marks units that hold such a function. Keep
their captures and consider only the remaining bindings.

    python3 tools/constraint_sweep.py ROM [UNIT ...] [-j 4] [--keep DIR]
"""
import argparse
from concurrent.futures import ProcessPoolExecutor
import os
from pathlib import Path
import re
import tempfile

from coverage_map import FIXED_REGISTERS
from layout import read_rom, rows
from source_tree import source as unit_source
from trial import trial

BINDING = re.compile(r'\bregister\s+((?:[^;{}()]|\([^()]*\))*?)\s*__asm__\s*\(\s*"\$f?\d+"\s*\)')
EMPTY = re.compile(r'__asm__\s*(?:__volatile__|volatile)?\s*\(\s*""')


def close(text, start):
    """Offset after the parenthesis group opening at start. Quotes hold no parentheses here."""
    depth = 0
    for i in range(start, len(text)):
        depth += (text[i] == "(") - (text[i] == ")")
        if depth == 0:
            return i + 1
    raise ValueError("unbalanced assembly")


def spans(text):
    """(start, end, replacement) for each constraint in source order."""
    found = [(m.start(), m.end(), m.group(1)) for m in BINDING.finditer(text)]
    for m in EMPTY.finditer(text):
        end = close(text, text.index("(", m.start()))
        found.append((m.start(), end, ""))
    return sorted(found)


def remove(text, chosen):
    for start, end, new in sorted(chosen, reverse=True):
        text = text[:start] + new + text[end:]
    return text


def braces(text):
    """Turn do { ... } while (0) macro wrappers into plain blocks."""
    out = []
    for define in re.split(r"(?m)^(?=#define )", text):
        if define.startswith("#define "):
            define = re.sub(r"\bdo\s*\{", "{", define) if re.search(r"\}\s*while\s*\(0\)", define) else define
            define = re.sub(r"\}\s*while\s*\(0\)", "}", define)
        out.append(define)
    return "".join(out)


def exact(rom, unit, text):
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder, unit + ".c")
        path.write_text(text)
        try:
            result = trial(rom, unit, src=path, quiet=True)
        except (Exception, SystemExit):  # a refused or invalid variant is simply not exact
            return False
        return all(r[0] for r in result.values())


def silence():
    """Compiler diagnostics from refused variants would bury the report."""
    null = os.open(os.devnull, os.O_WRONLY)
    os.dup2(null, 1)
    os.dup2(null, 2)


def greedy(rom, unit, text):
    gone = []
    for item in spans(text):
        if exact(rom, unit, remove(text, gone + [item])):
            gone.append(item)
    return gone


def sweep(job):
    rom_path, unit = job
    rom = read_rom(rom_path)
    text = unit_source(unit).read_text()
    every = spans(text)
    if not every:
        return unit, 0, "helper", [], text
    if not exact(rom, unit, text):
        return unit, len(every), "baseline differs", [], text
    if exact(rom, unit, remove(text, every)):
        return unit, len(every), "plain", every, remove(text, every)
    flat = braces(text)
    if flat != text:
        items = spans(flat)
        if exact(rom, unit, remove(flat, items)):
            return unit, len(every), "braces", items, remove(flat, items)
    gone = greedy(rom, unit, text)
    if flat != text and exact(rom, unit, flat):
        other = greedy(rom, unit, flat)
        if len(other) > len(gone):
            return unit, len(every), "braces greedy", other, remove(flat, other)
    return unit, len(every), "greedy", gone, remove(text, gone)


def state_units():
    owners = {(r["scope"], r["start"]): r["unit"] for r in rows("config/functions.tsv")}
    found = re.findall(r"(?m)^\| (\w+)/(\w+) \|.*\| State\. ", Path("docs/register-constraints.md").read_text())
    return {owners[key] for key in found}


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawTextHelpFormatter)
    parser.add_argument("rom")
    parser.add_argument("unit", nargs="*")
    parser.add_argument("-j", type=int, default=4)
    parser.add_argument("--keep", type=Path, help="write each reduced source here")
    args = parser.parse_args()
    owners = {r["name"]: r["unit"] for r in rows("config/functions.tsv")}
    units = args.unit or sorted({owners[n] for n in FIXED_REGISTERS})
    total = removed = 0
    state, free = state_units(), 0
    with ProcessPoolExecutor(args.j, initializer=silence) as pool:
        for unit, count, how, gone, text in pool.map(sweep, [(args.rom, u) for u in units]):
            total += count
            removed += len(gone)
            if gone or how == "baseline differs":
                note = "\tholds incoming state, review first" if unit in state else ""
                print(f"{unit}\t{how}\t{len(gone)}/{count}{note}", flush=True)
            free += bool(count) and len(gone) == count and unit not in state
            if gone and args.keep:
                args.keep.mkdir(parents=True, exist_ok=True)
                (args.keep / (unit + ".c")).write_text(text)
    print(f"{removed} of {total} constraints removable in {len(units)} units. "
          f"{free} units can lose all of theirs and hold no incoming state.")


if __name__ == "__main__":
    main()
