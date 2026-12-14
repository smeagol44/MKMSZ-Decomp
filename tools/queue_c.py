"""Prioritize small, called functions adjacent to work in progress. Optionally generate m2c drafts."""

import argparse
import subprocess
import sys
from collections import Counter, defaultdict
from pathlib import Path

from layout import BASE, OUT, rows
from native import records


def queue():
    counts = Counter()
    callers = defaultdict(set)
    functions = {(r["scope"], r["start"]): r["unit"] for r in records()}
    maintained = {("global", r["start"]) for r in rows("config/context.tsv")}
    for edge in rows(OUT / "flow.tsv"):
        if edge["kind"] not in ("call", "bal"):
            continue
        scope = "global" if int(edge["target"], 16) < BASE else edge["scope"]
        dest = scope, edge["target"]
        counts[dest] += 1
        unit = functions.get((edge["scope"], edge["entry"]))
        if unit:
            callers[dest].add(unit)
    result = []
    for r in rows(OUT / "entries.tsv"):
        key = r["scope"], r["entry"]
        size = int(r["bytes"])
        if (
            key in functions
            or key in maintained
            or not counts[key]
            or int(r["shared_bytes"])
            or int(r["open_edges"])
            or "," in r["ranges"]
            or size < 16
            or size > 512
            or not r["ranges"].startswith(key[1] + "-")
        ):
            continue
        result.append((*key, size, counts[key], ",".join(sorted(callers[key]))))
    result.sort(key=lambda r: (not r[4], r[2], -r[3], r[:2]))
    (OUT / "queue.tsv").write_text(
        "scope\tentry\tbytes\tcalls\tadjacent_units\n"
        + "".join("\t".join(map(str, r)) + "\n" for r in result)
    )
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--m2c", type=Path)
    parser.add_argument("--rom")
    parser.add_argument("--limit", type=int, default=10)
    args = parser.parse_args()
    todo = queue()
    print(len(todo), "bounded direct targets for review")
    if args.m2c and args.rom:
        folder = OUT / "drafts"
        folder.mkdir(exist_ok=True)
        count = 0
        for scope, addr, size, _, _ in todo[: args.limit]:
            proc = subprocess.run(
                [
                    sys.executable,
                    "tools/draft.py",
                    args.rom,
                    args.m2c,
                    scope,
                    "0x" + addr,
                    hex(size),
                ],
                capture_output=True,
            )
            path = folder / (scope + "_" + addr + (".error" if proc.returncode else ".c"))
            path.write_bytes(proc.stdout + proc.stderr)
            count += proc.returncode == 0
        print(count, "successful draft invocations")
