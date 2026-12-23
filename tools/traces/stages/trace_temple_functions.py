"""List the matched functions the translated-block probe sees in the Temple lab.

Runs the pad tape and the placed scenarios of `temple_reference`, and records
each block of original code that Unicorn translates. It keeps the blocks that
fall in functions with status `match` in config/functions.tsv and prints how
many bytes fall outside them. The table is not a census of everything that
executes, and a translated block is not proof that each instruction in it ran.

The tape stops at the handoff to Wind, the step of the last event in
temple-run.tsv. Its trailing idle steps already run Wind's opening menu.
`tape` counts the translated bytes of the pad tape alone. `all` adds the
placed scenarios, which move the player or force a state. `lab` is `replaced`
where the lab returns at the entry of the function: only its call was seen and
its body did not run. A function can be missing because the lab replaces its
caller (drawing, sound driver) or because no scenario reaches it.

    python3 tools/run_trace.py temple_functions ROM [--check | --write]

About 80 s on four cores.
"""
import argparse
from multiprocessing import Pool
from pathlib import Path

import unicorn

from layout import read_rom, require, rows
import semantics
from traces.combat.fight_lab import STUBS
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
            handoff = int(rows(trace_temple_run.EVENTS)[-1]["step"])
            trace_temple_run.play(rom, trace_temple_run.decode_tape(trace_temple_run.TAPE.read_text())[:handoff])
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
    lab = temple_lab.Temple(rom)
    # These two hooks only watch: the dispatcher and the arena and texture routines run as stock.
    replaced = set(lab.actions) - {temple_lab.DISPATCH, *temple_lab.STOCK}
    replaced |= {address for first, last in STUBS for address in range(first, last, 4)}
    matched = set()
    manifest = {(r["scope"], r["start"]): r for r in rows("config/functions.tsv") if r["status"] == "match"}
    reviews = semantics.reviews(sorted(Path("config/semantics").glob("*.tsv")), manifest)
    table = []
    for (scope, start), row in sorted(manifest.items()):
        if scope not in ("global", "overlay_temple"):
            continue
        own = set(range(int(start, 16), int(row["end"], 16), 4))
        matched |= own
        if own & every:
            review = reviews.get((scope, start), {})
            table.append((scope, start, row["name"], 4 * len(own), 4 * len(own & tape), 4 * len(own & every),
                          "replaced" if int(start, 16) in replaced else "stock", review.get("class", "unclassified"), review.get("subsystem", "-")))
    return table, 4 * len(tape - matched), 4 * len(every - matched)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("rom")
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    result, *outside = analyze(read_rom(args.rom))
    text = "\n".join(["scope\tstart\tname\tbytes\ttape\tall\tlab\treview\tsubsystem"] + ["\t".join(map(str, r)) for r in result]) + "\n"
    if args.write:
        TABLE.write_text(text)
    elif args.check:
        require(text == TABLE.read_text(), "the observed functions differ from temple-functions.tsv")
    for scope in ("overlay_temple", "global"):
        part = [r for r in result if r[0] == scope]
        tape = [r for r in part if r[4]]
        print(f"{scope}: tape {len(tape)} functions, {sum(r[4] for r in part):,} translated bytes; with placed scenarios "
              f"{len(part)} functions, {sum(r[5] for r in part):,} of {sum(r[3] for r in part):,}; "
              f"{sum(r[6] == 'replaced' for r in part)} replaced at entry ({sum(r[5] for r in part if r[6] == 'replaced'):,} bytes)")
    print(f"outside matched functions: {outside[0]:,} translated bytes on the tape, {outside[1]:,} with the placed scenarios")
