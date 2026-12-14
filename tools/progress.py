"""Render a measured snapshot only after a successful local mixed build."""
import json
import sys

from layout import OUT, SIZE, digest, layout, read_rom, require
from native import records


def report(rom):
    regions = {r.name: r for r in layout()[0]}
    functions = json.loads((OUT/"functions-O2.json").read_text())
    require(len(functions) == len(records()), "run make mixed first")
    compiled = 0
    for config, row in zip(records(), functions):
        require(all(row[k] == v for k,v in config.items()), "stale function report")
        if row["status"] == "match":
            r = regions[row["scope"]]
            start = r.start + int(row["start"], 16) - r.vma
            size = int(row["end"], 16) - int(row["start"], 16)
            require(row["exact"] and row["emitted"] == size and
                    digest(rom[start:start+size]) == row["sha256"], row)
            compiled += size
    totals = json.loads((OUT/"mixed.json").read_text())
    require(sum(totals.values()) == SIZE and totals["matching_c"] == compiled, "mixed totals")
    cpu = sum(r.end-r.start for r in regions.values() if r.role in ("asm", "cpu"))
    require(totals["cpu"]+totals["asm"]+compiled == cpu, "unclassified code")
    print(f"Matching C: {compiled:,} / {cpu:,} mapped CPU bytes ({compiled / cpu:.4%})")
    print(f"Of {len(functions)} attempted functions, {sum(r['exact'] for r in functions)} match")
    fallback = sum(row["expected"] for row in functions if row["status"] == "nonmatch")
    print(f"Nonmatching C covers {fallback:,} original bytes kept in generated assembly")
    print("All-game function denominator: unknown")
    if "--census" in sys.argv:
        data = json.loads((OUT/"census.json").read_text())
        require(data == json.loads(open("config/census.json").read()),"review the changed census snapshot")
        result = data["total"]
        require(sum(result["bytes"].values())==cpu,"census partition")
        flow = result["flow_bytes"]
        inside = compiled - result["matching_outside_flow"]
        print(f"Static flow including weak candidates: {inside:,} / {flow:,} ({inside/flow:.4%})")
        print(result["entries"])


if __name__ == "__main__":
    report(read_rom(OUT/"mixed.z64"))
