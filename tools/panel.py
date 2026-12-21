"""Recompile whole GCC units, compare linked symbol slices, retain disjoint tool outputs."""

import argparse
import csv
import json
from collections import Counter, defaultdict
from pathlib import Path

from source_tree import source as unit_source

from elftools.elf.elffile import ELFFile

import native
from layout import OUT, layout, read_rom
from tune import distance


def panel(rom):
    rows = native.records()
    regions = {r.name: r for r in layout()[0]}
    totals, wins = Counter(), defaultdict(list)
    profiles = {
        "stock": [],
        "mips2": ["-mips2"],
        "mips1": ["-mips1"],
        "no_schedule": ["-fno-schedule-insns"],
        "no_schedule2": ["-fno-schedule-insns2"],
        "no_strength": ["-fno-strength-reduce"],
        "no_expensive": ["-fno-expensive-optimizations"],
        "no_skip": ["-fno-cse-skip-blocks"],
        "no_rerun": ["-fno-rerun-cse-after-loop"],
    }
    # Compare both toolchains on single-function IDO sources without editing C.
    native.OUT = OUT / "panel" / "compiler"
    native.OUT.mkdir(parents=True, exist_ok=True)
    for r in rows:
        if r["compiler"] != "ido":
            continue
        unit, name = r["unit"], r["name"]
        pc = int(r["start"], 16)
        off = regions["global"].start + pc - regions["global"].vma
        original = rom[off : off + int(r["end"], 16) - pc]
        group = [other for other in rows if other["unit"] == unit]
        results = {}
        for compiler, source in [
            ("gcc", dict(native.compile_unit(unit, "-O2"))[name]),
            ("ido", unit_source(unit)),
        ]:
            if compiler == "ido" and len(group) > 1:
                code = native.ido_unit(group, rows, "-O2")[name]
            else:
                code = native.link(name, source, pc, native.symbols_for(r, rows), "-O2")
            results[compiler] = distance(original, code)
        print(name, "word edits", results, flush=True)
    for profile, extra in profiles.items():
        native.OUT = OUT / "panel" / profile
        native.OUT.mkdir(parents=True, exist_ok=True)
        measurements = []
        for unit in sorted({r["unit"] for r in rows if r["compiler"] == "gcc"}):
            functions = dict(native.compile_unit(unit, "-O2", flags=native.FLAGS + extra))
            for r in (row for row in rows if row["unit"] == unit):
                pc, name = int(r["start"], 16), r["name"]
                region = regions[r["scope"]]
                off = region.start + pc - region.vma
                target = rom[off : off + int(r["end"], 16) - pc]
                result = native.link(name, functions[name], pc, native.symbols_for(r, rows), "-O2")
                with (native.OUT / (name + ".o")).open("rb") as f:
                    rel = ELFFile(f).get_section_by_name(".rel.text")
                    nrel = rel.num_relocations() if rel else 0
                measurements.append(
                    (name, len(target), len(result), distance(target, result), nrel)
                )
                if target == result:
                    totals[profile] += 1
                    wins[name].append(profile)
        with (native.OUT / "scores.tsv").open("w") as f:
            writer = csv.writer(f, delimiter="\t")
            writer.writerow(("name", "original", "compiled", "word_edits", "relocations"))
            writer.writerows(measurements)
        print(profile, totals[profile], "of", len(measurements), flush=True)
    print("additional exact", {k: v for k, v in wins.items() if "stock" not in v})
    (OUT / "panel" / "exact.json").write_text(json.dumps(wins, indent=2) + "\n")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("rom")
    panel(read_rom(parser.parse_args().rom))
