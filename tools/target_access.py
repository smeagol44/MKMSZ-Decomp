"""Check the scoped inventory and replay allocation-dependent N64 accesses."""
import argparse
from collections import Counter
from pathlib import Path
import re
import subprocess
import sys

from layout import read_rom, require, rows
from traces import catalog as trace_catalog

CATALOG = Path("config/target_access.tsv")
ACCESS = re.compile(r"\bTARGET_(AT|DELAY_SLOT_AT|RECORD|SHIFT_COUNT)\s*\(")
FORMS = {"AT": "volatile", "DELAY_SLOT_AT": "delay", "RECORD": "record", "SHIFT_COUNT": "shift"}


def inventory(manifest, catalog, source=Path("src")):
    """Count source expressions, not dynamic executions or matching credit."""
    by_unit = {}
    for row in manifest:
        by_unit.setdefault(row["unit"], []).append(row)
    found = {}
    for path in source.rglob("*.c"):
        counts = Counter(ACCESS.findall(path.read_text()))
        if counts:
            found[path.stem] = tuple(counts[form] for form in FORMS)
    expected, reviewed = {}, set()
    probes = set()
    traces = trace_catalog()
    for r in catalog:
        unit = r["unit"]
        # A file that gathers several functions has one row per probe.
        require(unit in by_unit and (unit, r["probe"]) not in reviewed, ("unknown or duplicate unit", unit))
        reviewed.add((unit, r["probe"]))
        expected[unit] = tuple(a + int(r[column]) for a, column in
                               zip(expected.get(unit, (0,) * len(FORMS)), FORMS.values()))
        # Only the shift count is reviewed for both compilers.
        compilers = ("gcc",) if any(expected[unit][:3]) else ("gcc", "ido")
        require(all(x["scope"] == r["scope"] and x["status"] == "match" and
                    x["compiler"] in compilers for x in by_unit[unit]), ("scope or profile", unit))
        probe = r["probe"]
        require(re.fullmatch(r"\w+", probe) and
                (probe[6:] in traces if probe.startswith("trace_") else
                 Path("tools", probe + ".py").is_file()), ("missing probe", unit))
        require(re.fullmatch(r"docs/(?:[\w-]+/)*[\w-]+\.md", r["evidence"]) and
                Path(r["evidence"]).is_file(), ("missing evidence", unit))
        probes.add(r["probe"])
    require(expected and found == expected,
            ("review changed target accesses", sorted(found.items() ^ expected.items())))
    return sorted(expected), sorted(probes)


def replay(rom, ps1):
    from trial import compile_selected
    from workbench import goal

    data = read_rom(rom)
    units, probes = inventory(rows("config/functions.tsv"), rows(CATALOG))
    for r, body in compile_selected(data, units):
        start, end = (int(r[k], 16) for k in ("start", "end"))
        require(r.get("linked_start", r["start"]) == r["start"] and
                body == goal(data, r["scope"], start, end),
                ("target access body differs", r["scope"], r["start"]))
    # Every loaded instruction in each linked body has just been compared.
    # Use the authenticated image as the common input to the stock probes.
    for tool in ["trace_low_access", *probes]:
        extra = {"trace_particle_emitter": [ps1], "trace_contact_effects": [ps1],
                 "clone_stores": ["--compare"]}.get(tool, [])
        command = (["tools/run_trace.py", tool[6:]] if tool.startswith("trace_")
                   else [f"tools/{tool}.py"])
        subprocess.run([sys.executable, *command, rom, *extra], check=True)
    print(f"Exact target access units: {len(units)}. Site probes: {len(probes)}.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    parser.add_argument("ps1_zip")
    args = parser.parse_args()
    replay(args.rom, args.ps1_zip)
