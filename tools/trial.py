"""Compare complete GCC or IDO units with the stock ROM and optionally a trusted report.

Diagnostic only. It never edits the manifest. Functions are taken from
config/functions.tsv (any status), so add a nonmatch row first.

    python3 tools/trial.py ROM UNIT [UNIT ...] [--against REPORT] [--diff NAME] [--src FILE]
"""
import argparse
import difflib
import json
import struct
import sys
import tempfile
from pathlib import Path

import rabbitizer as rz

sys.path.insert(0, str(Path(__file__).parent))
from census import transfer  # noqa: E402
from layout import digest, layout, read_rom, require  # noqa: E402
import native  # noqa: E402


def instruction_text(word, pc):
    ins = rz.Instruction(word, vram=pc)
    kind, dst, delay, _ = transfer(pc, word) or (None, None, "none", False)
    target = None
    if dst is not None:
        # Keep ordinary branches relative for alignment after an insertion.
        target = f".{(dst - pc) // 4:+d}" if kind == "branch" else f"0x{dst & 0xFFFFFFFF:08X}"
    text = " ".join(ins.disassemble(immOverride=target).split())
    if delay != "none":
        text += f" [delay={delay}]"
    return f"{word:08X}  {text}"


def disasm(data, vram):
    """Keep every linked word visible, even if two disassembly aliases coincide."""
    names, pseudos = rz.config.regNames_namedRegisters, rz.config.pseudos_enablePseudos
    try:
        rz.config.regNames_namedRegisters = True
        rz.config.pseudos_enablePseudos = False
        return [instruction_text(w, vram + 4 * i)
                for i, (w,) in enumerate(struct.iter_unpack(">I", data))]
    finally:
        rz.config.regNames_namedRegisters = names
        rz.config.pseudos_enablePseudos = pseudos


def selected(rows, units):
    requested = set(units)
    missing = requested - {r["unit"] for r in rows}
    require(requested and not missing, f"empty or unknown units: {sorted(missing)}")
    return {r["name"] for r in rows if r["unit"] in requested}


def compile_selected(rom, units, opt="-O2", src=None):
    names = selected(native.records(), units)
    require(src is None or len(units) == 1, "one complete unit per source override")
    sources = {units[0]: Path(src).resolve()} if src is not None else None
    regions = {r.name: r for r in layout()[0]}
    vectors = []
    previous = native.OUT
    try:
        with tempfile.TemporaryDirectory() as tmp:
            native.OUT = Path(tmp)
            bodies = list(native.compile_all(opt, only=names, vectors=vectors, sources=sources))
    finally:
        native.OUT = previous
    require(len(bodies) == len(names) and {r["name"] for r, _ in bodies} == names,
            "incomplete unit output")
    for spec, data in vectors:
        region, offset = spec.location()
        start = regions[region].start + offset
        require(len(data) == spec.size and data == rom[start:start + spec.size],
                f"relocated data differs for {spec.scope}/{spec.site:08X}")
    return bodies


def compare_report(previous, measured):
    """Include peers removed or moved out of a unit, and changed fallback code."""
    units = {r["unit"] for r in measured}
    old = [r for r in previous if r["unit"] in units]
    require(measured and len(old) == len(measured), "unit membership changed")
    for before, after in zip(old, measured):
        require(before == after and after["exact"] == (after["status"] == "match"),
                f"{after['scope']}/{after['name']}: code, status or manifest changed")


def trial(rom, unit, opt="-O2", show=None, src=None, quiet=False, *, against=None):
    units = [unit] if isinstance(unit, str) else unit
    require(against is None or opt == "-O2", "report comparisons require -O2")
    previous = json.loads(Path(against).read_text()) if against is not None else None
    bodies = compile_selected(rom, units, opt, src)
    regions = {r.name: r for r in layout()[0]}
    measured = []
    results = {}
    for r, got in bodies:
        region = regions[r["scope"]]
        a, e = (int(r[k], 16) - region.vma + region.start for k in ("start", "end"))
        want = rom[a:e]
        linked = r.get("linked_start", r["start"])
        differences = [i for i in range(0, max(len(want), len(got)), 4)
                       if want[i:i+4] != got[i:i+4]]
        words = len(differences)
        edits = 0
        if words or linked != r["start"]:
            x, y = disasm(want, int(r["start"], 16)), disasm(got, int(linked, 16))
            ops = difflib.SequenceMatcher(None, x, y, autojunk=False)
            edits = sum(max(i2 - i1, j2 - j1)
                        for t, i1, i2, j1, j2 in ops.get_opcodes() if t != "equal")
        exact = want == got and linked == r["start"]
        measured.append(dict(r, expected=len(want), emitted=len(got), exact=exact,
                             first_difference=differences[0] if differences else None,
                             sha256=digest(got)))
        results[r["name"]] = (exact, edits, len(got), len(want))
        if not quiet:
            if linked != r["start"]:
                print(f"{r['name']}: linked at {linked}, expected {r['start']}")
            print(f"{r['name']}: {'EXACT' if exact else 'diff'} len {len(got)}/{len(want)} "
                  f"words {words} edits {edits}")
        if show in (r["name"], "all") and not exact:
            for line in difflib.unified_diff(x, y, "rom", "c", lineterm="", n=3):
                print("   ", line)
    if against is not None:
        compare_report(previous, measured)
        if not quiet:
            print(f"Verified selected outputs {len(bodies)}, units {len(set(units))}")
    return results


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("rom")
    p.add_argument("unit", nargs="+")
    p.add_argument("--against", type=Path, help="trusted functions-O2.json for selected units")
    p.add_argument("--opt", default="-O2")
    p.add_argument("--diff")
    p.add_argument("--src")
    a = p.parse_args()
    trial(read_rom(a.rom), a.unit, a.opt, a.diff, a.src, against=a.against)
