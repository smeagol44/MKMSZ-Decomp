"""Replay improved linked drafts under GCC 2.7.2 and inspect phase differences."""

import argparse
import json
from pathlib import Path
import re
import native
from layout import OUT, layout, rows, read_rom, require
from frontier import slice_at, write
from rtl import section
from tune import distance, frame_size


def replay(folder, stem, dest, pc, goal, score):
    dest.mkdir(parents=True, exist_ok=True)
    native.OUT = dest
    name = f"func_{pc:X}"
    src = dest / "input.c"
    src.write_bytes((folder / (stem + ".c")).read_bytes())
    asm = dict(native.compile_unit("trial", "-O2", src, native.FLAGS + ["-da"]))[name]
    body = native.link(name, asm, pc, (folder / (stem + ".ld")).read_text(), "-O2")
    require(
        body == (folder / (stem + ".bin")).read_bytes()
        and distance(goal, body) == score,
        folder,
    )

    def dump(phase):
        return section(dest / ("trial.i." + phase), name)

    greg = dump("greg")
    order = re.search(r";; (\d+) regs to allocate", greg)
    schedule = re.findall(r";; total time = (\d+)", dump("sched2"))
    return (
        score,
        frame_size(body),
        dump("rtl").count("zero_extend:"),
        dump("combine").count("zero_extend:"),
        int(order[1]) if order else 0,
        len(re.findall(r"\d+ in \d+", greg)),
        len(schedule),
        sum(map(int, schedule)),
    )


def report(rom, baseline):
    regs = {r.name: r for r in layout()[0]}
    for r in rows(OUT / "large.tsv"):
        if not r["before"] or r["before"] == r["after"]:
            continue
        key = r["scope"] + "_" + r["entry"]
        goal = slice_at(rom, regs, r)
        info = json.loads((baseline / key / "diff.json").read_text())
        blocks = ",".join(b["rom"] for b in info["changes"])
        for stage, folder, stem in [
            ("before", baseline / key, "best"),
            ("after", OUT / "large_trials" / key, "candidate"),
        ]:
            yield (
                key,
                blocks,
                stage,
                *replay(
                    folder,
                    stem,
                    OUT / "phase_pairs" / key / stage,
                    int(r["entry"], 16),
                    goal,
                    int(r[stage]),
                ),
            )


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("rom")
    p.add_argument("baseline", type=Path)
    args = p.parse_args()
    write(
        OUT / "large_rtl.tsv",
        "identity original_changed_blocks stage edits frame rtl_zero_ext combine_zero_ext global_pseudos allocations blocks schedule_sum",
        report(read_rom(args.rom), args.baseline),
    )
