"""List every function the stock Temple stage executes, with its review class.

Runs the pad tape and the reference scenarios, and records each translated
block of original code. `run` counts the bytes executed by the tape alone and
`all` adds the scenarios. A function can be missing because the lab replaces
its caller (drawing, sound driver) or because no scenario reaches it. The
table is a work list for a port. It proves neither reachability nor coverage
of every state.

    python3 tools/run_trace.py temple_functions ROM [--check | --write]

About 80 s on four cores.
"""
import argparse
from multiprocessing import Pool
from pathlib import Path

import unicorn

from layout import read_rom, require, rows
import semantics
from traces.stages import temple_lab, trace_temple_reference, trace_temple_run

TABLE = Path("docs/campaigns/sigma/sigma5/temple-functions.tsv")


def job(item):
    """One scenario with every new block recorded. The stage objects are created inside the scenario."""
    name, rom = item
    found = set()
    start = temple_lab.Temple._start

    def watched(stage, *args):
        stage.cpu.hook_add(unicorn.UC_HOOK_EDGE_GENERATED,
                           lambda _cpu, block, _before, _: found.add((block.pc & 0xFFFFFFFF, block.size)))
        start(stage, *args)

    temple_lab.Temple._start = watched
    try:
        if name == "tape":
            trace_temple_run.play(rom, trace_temple_run.decode_tape(trace_temple_run.TAPE.read_text()))
        else:
            trace_temple_reference.run((name, rom))
    finally:
        temple_lab.Temple._start = start
    return name, found


def words(blocks):
    return {address for start, size in blocks for address in range(start, start + size, 4)}


def analyze(rom):
    # The tape is the longest job, so it starts first.
    with Pool(4) as pool:
        found = dict(pool.imap_unordered(job, [(name, rom) for name in ("tape", *trace_temple_reference.SCENARIOS)]))
    tape, every = words(found["tape"]), words(set().union(*found.values()))
    manifest = {(r["scope"], r["start"]): r for r in rows("config/functions.tsv") if r["status"] == "match"}
    reviews = semantics.reviews(sorted(Path("config/semantics").glob("*.tsv")), manifest)
    table = []
    for (scope, start), row in sorted(manifest.items()):
        if scope not in ("global", "overlay_temple"):
            continue
        own = set(range(int(start, 16), int(row["end"], 16), 4))
        if own & every:
            review = reviews.get((scope, start), {})
            table.append((scope, start, row["name"], 4 * len(own), 4 * len(own & tape), 4 * len(own & every),
                          review.get("class", "unclassified"), review.get("subsystem", "-")))
    return table


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("rom")
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    result = analyze(read_rom(args.rom))
    text = "\n".join(["scope\tstart\tname\tbytes\trun\tall\treview\tsubsystem"] + ["\t".join(map(str, r)) for r in result]) + "\n"
    if args.write:
        TABLE.write_text(text)
    elif args.check:
        require(text == TABLE.read_text(), "the executed functions differ from temple-functions.tsv")
    for scope in ("overlay_temple", "global"):
        part = [r for r in result if r[0] == scope]
        print(f"{scope}: {len(part)} functions, {sum(r[4] for r in part):,} bytes on the tape, {sum(r[5] for r in part):,} of "
              f"{sum(r[3] for r in part):,} with the scenarios")
