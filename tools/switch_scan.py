"""Recheck scoped vectors and report case-sensitive liveness and frame gaps."""
from collections import Counter
import sys

from census import switch, unpack
from divergence import analyze
from frontier import slice_at, write
from layout import OUT, digest, layout, read_rom, require, rows
from native import records
from switch_data import catalog, snapshot

WIDTH = {"lb": 1, "lbu": 1, "sb": 1, "lh": 2, "lhu": 2, "sh": 2,
         "lw": 4, "lwu": 4, "sw": 4, "lwc1": 4, "swc1": 4,
         "ld": 8, "sd": 8, "ldc1": 8, "sdc1": 8}


def frame_gaps(report):
    """Unreferenced intervals above the o32 argument home area, not inferred locals."""
    n = report["frame"]
    if not n:
        return []
    used = set()
    for off, refs in report["stack"].items():
        for _, op, reg in refs:
            if op == "addiu" and reg == "sp":
                continue
            if op not in WIDTH:
                return None  # escaped address or unsupported access
            used.update(range(off, off + WIDTH[op]))
    gaps = []
    start = None
    for pos in range(16, n + 1):
        if pos == n or pos in used:
            if start is not None and pos - start >= 8:
                gaps.append((start, pos))
            start = None
        elif start is None:
            start = pos
    return gaps


def scan(rom):
    require(list(snapshot(rom)) == open_catalog(), "switch census mismatch")
    regions = {r.name: r for r in layout()[0]}
    maintained = {(r["scope"], r["start"]) for r in records() if r["status"] == "match"}
    pending = set(catalog())
    for row in rows(OUT / "entries.tsv"):
        scope, entry = row["scope"], row["entry"]
        pc = int(entry, 16)
        if row["ranges"] != f'{entry}-{pc + int(row["bytes"]):08X}' or int(row["shared_bytes"]):
            continue
        tables = [t for t in pending if t.scope == scope and pc <= t.site < pc + int(row["bytes"])]
        if not tables:
            continue
        body = slice_at(rom, regions, row)
        code = unpack(body, 0, len(body), pc)
        cases = {}
        for t in tables:
            region, offset = t.location()
            pos = regions[region].start + offset
            raw = rom[pos:pos + t.size]
            require(digest(raw) == t.sha256, "table digest")
            slots = unpack(raw, 0, t.size, t.base)
            require(switch(code, t.site, slots) == (t.base, list(slots.values())), "dispatch")
            cases[t.site] = tuple(slots.values())
            pending.remove(t)
        report = analyze(body, pc, cases=cases)
        gaps = frame_gaps(report)
        live = {int(b["end"], 16) - 8: b["live_in"] for b in report["blocks"] if b["exit"] == "jr"}
        status = "matched" if (scope, entry) in maintained else "review"
        yield (scope, entry, len(body), status, row["evidence"] or "-", len(cases),
               sum(map(len, cases.values())), report["frame"] or "-",
               "unknown" if gaps is None else ",".join(f"{a:X}-{b:X}" for a, b in gaps) or "-",
               ";".join(",".join(live[site]) for site in sorted(cases)))
    require(not pending, "missing or ambiguous switch owners")


def open_catalog():
    from pathlib import Path
    return Path("config/switches.tsv").read_text().splitlines()


if __name__ == "__main__":
    result = list(scan(read_rom(sys.argv[1])))
    write(OUT / "switch_scan.tsv", "scope entry bytes status evidence tables slots frame gaps_hex dispatch_live_in",
          result)
    print(Counter(row[3] for row in result), sum(r[5] for r in result), "vectors")
