"""Measure host portability diagnostics at recorded milestones with one method.

Each row applies the current probe (tools/portability.py), root-cause audit
and target layout probe to the source tree of one merged milestone, so rows
are comparable with each other. They are not comparable with receipts made
by other methods. A milestone's tree is checked out into a temporary
worktree; nothing in it is modified. The pinned cc1 comes from `make setup`.

    python3 tools/portability_history.py --at "Omega XIII:156:18f88d0..."
"""

import argparse
import csv
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
HISTORY = ROOT / "tracker/records/portability-history.tsv"
METHOD = "delta4-v1"
FIELDS = ["milestone", "pr", "revision", "method", "compiler", "units",
          "rejected_32", "rejected_64", "error_roots_64", "layout_only_64",
          "objects_rejected_32", "register_binding_units",
          "cast_align_32", "pointer_to_int_64", "int_to_pointer_64",
          "layout_types", "layout_m64_different", "layout_m32_different", "assertion_sites"]


def run(*args, cwd):
    return subprocess.run([sys.executable, *args], cwd=cwd, check=True, capture_output=True, text=True,
                          env=dict(os.environ, PYTHONPATH=str(ROOT / "tools")))


def measure(tree, cc1):
    """One row of counts for the source tree rooted at `tree`."""
    tools = ROOT / "tools"
    with tempfile.TemporaryDirectory() as temp:
        probe, audit, layout = (Path(temp) / f for f in ("probe.json", "audit.json", "layout.json"))
        run(str(tools / "portability.py"), cwd=tree)
        os.replace(Path(tree) / "build/portability.json", probe)
        run(str(tools / "portability_audit.py"), str(probe), "-o", str(audit), "--objects", cwd=tree)
        run(str(tools / "layout_probe.py"), "--cc1", str(cc1), "-o", str(layout), cwd=tree)
        p, a, l = (json.loads(f.read_text()) for f in (probe, audit, layout))
    pro, obj, summ = a["profiles"], a["objects"], l["summary"]
    combos = pro["64"]["combinations"]
    return dict(
        compiler=p["compiler"], units=a["units"],
        rejected_32=pro["32"]["rejected"], rejected_64=pro["64"]["rejected"],
        error_roots_64=pro["64"]["error_roots"],
        layout_only_64=sum(c["units"] for c in combos
                           if all(r.startswith("layout-assertion:") for r in c["roots"])),
        objects_rejected_32=obj["32"]["rejected"],
        register_binding_units=obj["32"]["categories"].get("register-binding", 0),
        cast_align_32=p["32"]["per_location"].get("-Wcast-align", 0),
        pointer_to_int_64=p["64"]["per_location"].get("-Wpointer-to-int-cast", 0),
        int_to_pointer_64=p["64"]["per_location"].get("-Wint-to-pointer-cast", 0),
        layout_types=summ["types"], layout_m64_different=summ["m64"]["different"],
        layout_m32_different=summ["m32"]["different"], assertion_sites=summ["assertions"]["sites"])


def read():
    if not HISTORY.is_file():
        return []
    with HISTORY.open(newline="") as f:
        return list(csv.DictReader(f, delimiter="\t"))


def write(rows):
    with HISTORY.open("w", newline="") as f:
        w = csv.DictWriter(f, FIELDS, delimiter="\t", lineterminator="\n")
        w.writeheader()
        w.writerows(rows)


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--at", action="append", required=True, metavar="MILESTONE:PR:SHA",
                        help="a merged milestone from docs/progress-history.tsv")
    parser.add_argument("--cc1", default=str(ROOT / ".toolchain/cc1"))
    args = parser.parse_args()
    known = {(r["milestone"], r["pr"]) for r in csv.DictReader(
        (ROOT / "docs/progress-history.tsv").open(), delimiter="\t")}
    rows = {(r["revision"], r["method"]): r for r in read()}
    for spec in args.at:
        milestone, pr, sha = spec.rsplit(":", 2)
        if (milestone, pr) not in known or len(sha) != 40:
            parser.error(f"{spec}: not a recorded milestone with a full commit SHA")
        subprocess.run(["git", "cat-file", "-e", sha + "^{commit}"], cwd=ROOT, check=True)
        with tempfile.TemporaryDirectory() as temp:
            tree = Path(temp) / "tree"
            subprocess.run(["git", "worktree", "add", "--detach", "-q", str(tree), sha], cwd=ROOT, check=True)
            try:
                row = measure(tree, Path(args.cc1).resolve())
            finally:
                subprocess.run(["git", "worktree", "remove", "--force", str(tree)], cwd=ROOT, check=True)
        rows[(sha, METHOD)] = dict(milestone=milestone, pr=pr, revision=sha, method=METHOD, **row)
        print(milestone, {k: v for k, v in row.items() if k != "compiler"})
    order = {m: i for i, m in enumerate(r["milestone"] for r in csv.DictReader(
        (ROOT / "docs/progress-history.tsv").open(), delimiter="\t"))}
    write(sorted(rows.values(), key=lambda r: (order.get(r["milestone"], 1e9), r["method"])))
    print(HISTORY)


if __name__ == "__main__":
    main()
