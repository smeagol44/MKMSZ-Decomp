"""Apply reviewed descriptive names to exact numeric labels.

Input: a TSV with columns scope, start, name (see docs/semantics.md).
For each row the tool changes only the spelling of the numeric label in the
manifest, the digest key, linker scripts and active C sources, then appends
the migration row with the unchanged digest. It refuses anything other than
an address-derived old name, a duplicate destination or a spelling already
used anywhere in src/ or config/. Other mentions (tools, tests, experiments,
docs) are listed for manual classification and never rewritten.

    python3 tools/rename_function.py RENAMES.tsv [--apply]

A descriptive name that turned out wrong, or a library routine whose own name
became known, is replaced with --correct. The table then needs a fourth
column, evidence. The migration row keeps the numeric label and takes the new
name, and config/semantic-corrections.tsv records what it replaced and why.

    python3 tools/rename_function.py CORRECTIONS.tsv --correct [--apply]
"""

import argparse
import csv
import re
from pathlib import Path

FUNCTIONS = Path("config/functions.tsv")
DIGESTS = Path("config/matches.sha256")
MIGRATIONS = Path("config/semantic-renames.tsv")
CORRECTIONS = Path("config/semantic-corrections.tsv")
LINKER = [Path("config/symbols.ld"), *sorted(Path("config").glob("overlay_*.ld"))]
SOURCES = sorted(Path("src").rglob("*.[ch]"))
REPORTED = ("tools", "tests", "experiments", "docs", "tracker", "ps1")


def fail(message):
    raise SystemExit(f"rename_function: {message}")


def plan(path, correct=False):
    with FUNCTIONS.open(encoding="utf-8") as f:
        manifest = {(r["scope"], r["start"]): r for r in csv.DictReader(f, delimiter="\t")}
    digests = {}
    for line in DIGESTS.read_text().splitlines():
        sha, key = line.split(" ", 1)
        digests[key] = sha
    names = {r["name"] for r in manifest.values()}
    corpus = "\n".join(p.read_text() for p in SOURCES + LINKER)
    renames = []
    with open(path, encoding="utf-8") as f:
        for r in csv.DictReader(f, delimiter="\t"):
            key = (r["scope"], r["start"])
            row = manifest.get(key) or fail(f"no manifest row {key}")
            old, new = row["name"], r["name"]
            if row["status"] != "match":
                fail(f"{key} is not exact")
            spelling = r"[A-Za-z_][A-Za-z0-9_]*" if correct else r"[a-z][a-z0-9_]*"
            if not re.fullmatch(spelling, new) or re.search(r"_[0-9A-Fa-f]{8}$", new):
                fail(f"bad name {new}")
            numeric = old.endswith(r["start"]) and re.fullmatch(r"\w+_[0-9A-F]{8}", old)
            if correct and (numeric or not r["evidence"].strip()):
                fail(f"{key} needs a descriptive name to correct and evidence")
            if not correct and not numeric:
                fail(f"{key} already carries a descriptive name {old}")
            if new in names or re.search(rf"\b{new}\b", corpus):
                fail(f"{new} is already used")
            sha = digests.get(f'{r["scope"]}/{old}') or fail(f"no digest for {old}")
            names.add(new)
            renames.append((r["scope"], r["start"], old, new, sha, r["evidence"] if correct else None))
    return renames


def rewrite(path, pattern, repl):
    text = path.read_text()
    new = pattern.sub(repl, text)
    if new != text:
        path.write_text(new)
        return 1
    return 0


def apply(renames):
    mapping = {old: new for _, _, old, new, *_ in renames}
    pattern = re.compile(r"\b(" + "|".join(map(re.escape, mapping)) + r")\b")
    repl = lambda m: mapping[m.group(1)]
    changed = sum(rewrite(p, pattern, repl) for p in SOURCES + LINKER)
    # Manifest name column and digest keys: exact field replacement only.
    lines = FUNCTIONS.read_text().splitlines(keepends=True)
    by_key = {(s, a): n for s, a, _, n, *_ in renames}
    out = []
    for line in lines:
        f = line.rstrip("\n").split("\t")
        if len(f) == 7 and (f[6], f[0]) in by_key:
            f[3] = by_key[(f[6], f[0])]
            line = "\t".join(f) + "\n"
        out.append(line)
    FUNCTIONS.write_text("".join(out))
    keys = {f"{s}/{o}": f"{s}/{n}" for s, _, o, n, *_ in renames}
    DIGESTS.write_text("".join(
        f"{sha} {keys.get(k, k)}\n" for sha, k in
        (line.split(" ", 1) for line in DIGESTS.read_text().splitlines())))
    corrected = {(s, a): new for s, a, _, new, _, evidence in renames if evidence}
    if corrected:
        rows = [line.split("\t") for line in MIGRATIONS.read_text().splitlines()]
        for r in rows:
            r[3] = corrected.get((r[0], r[1]), r[3])
        MIGRATIONS.write_text("".join("\t".join(r) + "\n" for r in rows))
    with (CORRECTIONS if corrected else MIGRATIONS).open("a", encoding="utf-8") as f:
        for scope, start, old, new, sha, evidence in renames:
            f.write(f"{scope}\t{start}\t{old}\t{new}\t{evidence or sha}\n")
    return changed


def mentions(renames):
    olds = [old for _, _, old, *_ in renames]
    pattern = re.compile(r"\b(" + "|".join(map(re.escape, olds)) + r")\b")
    for top in REPORTED:
        for p in sorted(Path(top).rglob("*")):
            if p.is_file() and p.suffix in (".py", ".md", ".tsv", ".c", ".h", ".lua", ".json", ".txt"):
                hits = set(pattern.findall(p.read_text(errors="ignore")))
                if hits:
                    print(f"  mention {p}: {' '.join(sorted(hits))}")


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("table")
    parser.add_argument("--apply", action="store_true")
    parser.add_argument("--correct", action="store_true",
                        help="replace descriptive names, with an evidence column")
    args = parser.parse_args()
    renames = plan(args.table, args.correct)
    print(f"{len(renames)} renames planned")
    mentions(renames)
    if args.apply:
        print(f"{apply(renames)} source and linker files rewritten")


if __name__ == "__main__":
    main()
