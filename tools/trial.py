"""Compile one GCC source unit and diff each function against the stock ROM.

Diagnostic only. It never edits the manifest. Functions are taken from
config/functions.tsv (any status), so add a nonmatch row first.

    python3 tools/trial.py ROM UNIT [--opt -O2] [--diff NAME] [--src FILE]
"""
import argparse
import difflib
import struct
import sys
from pathlib import Path

import rabbitizer as rz

sys.path.insert(0, str(Path(__file__).parent))
from layout import layout, read_rom  # noqa: E402
from native import FLAGS, OUT, compile_unit, link, records, symbols_for  # noqa: E402

rz.config.regNames_namedRegisters = True
rz.config.pseudos_enablePseudos = False


def disasm(data, vram):
    out = []
    for i, (w,) in enumerate(struct.iter_unpack(">I", data)):
        ins = rz.Instruction(w, vram=vram + 4 * i)
        text = ins.disassemble(immOverride=None)
        if ins.isJump() and not ins.isJrRa() and ins.uniqueId != rz.InstrId.cpu_jr:
            text = text.split()[0] + " <target>"
        elif ins.isBranch():
            text = text.rsplit(",", 1)[0] + f", .{(ins.getBranchOffset())//4:+d}"
        out.append(" ".join(text.split()))
    return out


def trial(rom, unit, opt="-O2", show=None, src=None, quiet=False):
    OUT.mkdir(parents=True, exist_ok=True)
    rows = records()
    group = [r for r in rows if r["unit"] == unit]
    if not group:
        raise SystemExit(f"no manifest rows for unit {unit}")
    if {r["compiler"] for r in group} == {"ido"}:
        # IDO units are compiled by the link step; one function per trial.
        source = Path(src) if src else Path("src") / (unit + ".c")
        bodies = {r["name"]: source.resolve() for r in group}
    else:
        bodies = dict(compile_unit(unit, opt, Path(src) if src else None, FLAGS))
    regions = {r.name: r for r in layout()[0]}
    results = {}
    for r in group:
        region = regions[r["scope"]]
        a, e = (int(r[k], 16) - region.vma + region.start for k in ("start", "end"))
        want = rom[a:e]
        if r["name"] not in bodies:
            print(f"{r['name']}: not emitted")
            continue
        try:
            got = link(r["name"], bodies[r["name"]], int(r["start"], 16), symbols_for(r, rows), opt)
        except Exception as exc:  # link failures are reported, not fatal
            print(f"{r['name']}: link failed: {exc}")
            continue
        x, y = disasm(want, int(r["start"], 16)), disasm(got, int(r["start"], 16))
        words = sum(1 for i in range(max(len(want), len(got)) // 4)
                    if want[4*i:4*i+4] != got[4*i:4*i+4])
        ops = difflib.SequenceMatcher(None, x, y, autojunk=False)
        edits = sum(max(i2 - i1, j2 - j1) for t, i1, i2, j1, j2 in ops.get_opcodes() if t != "equal")
        exact = want == got
        results[r["name"]] = (exact, edits, len(got), len(want))
        if not quiet:
            print(f"{r['name']}: {'EXACT' if exact else 'diff'} len {len(got)}/{len(want)} "
                  f"words {words} edits {edits}")
        if show in (r["name"], "all") and not exact:
            for line in difflib.unified_diff(x, y, "rom", "c", lineterm="", n=3):
                print("   ", line)
    return results


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("rom")
    p.add_argument("unit")
    p.add_argument("--opt", default="-O2")
    p.add_argument("--diff")
    p.add_argument("--src")
    a = p.parse_args()
    trial(read_rom(a.rom), a.unit, a.opt, a.diff, a.src)
