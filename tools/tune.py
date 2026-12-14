"""Evaluate finite C variations with decomp-permuter's parser and stock relocation rules."""

import argparse
import csv
import json
import struct
import sys
from pathlib import Path

from rapidfuzz.distance import Levenshtein

import native
from layout import OUT, layout, read_rom, require


def distance(goal, actual):
    return Levenshtein.distance(
        [goal[i : i + 4] for i in range(0, len(goal), 4)],
        [actual[i : i + 4] for i in range(0, len(actual), 4)],
    )


def frame_size(code):
    """Recognize addiu sp,sp,-N in the first eight prologue words."""
    for word, in struct.iter_unpack(">I", code[:32]):
        if word >> 16 == 0x27BD and word & 0x8000:
            return 65536 - (word & 65535)
    return None


def template_source(template):
    if template.suffix != ".json":
        return template.read_text()
    spec = json.loads(template.read_text())
    text = Path(spec["source"]).read_text()
    for choices in spec["choices"]:
        old = choices[0]
        require(text.count(old) == 1, ("stale or ambiguous variant", old))
        text = text.replace(old, "PERM_GENERAL(" + ",".join(choices) + ")")
    return text


def search(rom, repo, template, names, limit, seed_only=None):
    sys.path.insert(0, str(repo.resolve()))
    from src.perm.parse import perm_parse
    from src.perm.perm import EvalState

    tree = perm_parse(template_source(template))
    require(not tree.is_random() and tree.perm_count <= limit, "use bounded PERM_GENERAL variants")
    if seed_only is not None:
        require(0 <= seed_only < tree.perm_count, "invalid seed")
        folder = OUT / "tuning"
        folder.mkdir(parents=True, exist_ok=True)
        dest = folder / f"{template.stem}.{seed_only}.c"
        dest.write_text(tree.evaluate(seed_only, EvalState()))
        print(dest)
        return
    rows = native.records()
    wanted = [r for r in rows if r["name"] in names]
    require(len(wanted) == len(names) and all(r["compiler"] == "gcc" for r in wanted), names)
    regions = {r.name: r for r in layout()[0]}
    native.OUT = OUT / "tuning"
    native.OUT.mkdir(parents=True, exist_ok=True)
    source = native.OUT / "variant.c"
    best = {}
    with (native.OUT / "results.tsv").open("w") as f:
        report = csv.writer(f, delimiter="\t")
        report.writerow(["seed", "name", "word_edits", "bytes", "target_frame", "trial_frame"])
        for seed in range(tree.perm_count):
            source.write_text(tree.evaluate(seed, EvalState()))
            bodies = dict(native.compile_unit("variant", "-O2", source))
            for r in wanted:
                name, addr = r["name"], int(r["start"], 16)
                region = regions[r["scope"]]
                start = region.start + addr - region.vma
                goal = rom[start : start + int(r["end"], 16) - addr]
                code = native.link(name, bodies[name], addr, native.symbols_for(r, rows), "-O2")
                score = distance(goal, code)
                report.writerow([seed, name, score, len(code), frame_size(goal), frame_size(code)])
                if name not in best or score < best[name][0]:
                    best[name] = (score, seed)
                    (native.OUT / (name + ".best.c")).write_text(source.read_text())
    print("Best (word edits, seed)", best)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("rom")
    parser.add_argument("permuter", type=Path)
    parser.add_argument("template", type=Path)
    parser.add_argument("names", nargs="+")
    parser.add_argument("--limit", type=int, default=256)
    parser.add_argument("--export-seed", type=int, help="write a single local variant without compiling")
    args = parser.parse_args()
    search(read_rom(args.rom), args.permuter, args.template, args.names, args.limit, args.export_seed)
