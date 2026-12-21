"""Rebuild the scoped Task 8A review from the pre-integration context."""

import argparse
import io
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tarfile
import tempfile

from draft import export
from frontier import identity, write
from layout import OUT, read_rom, require, rows
from promote import ACCEPTED

BASE = "4ef42ec085af7e43e77c2af56a02a813991cfa9d"
REVIEW = Path("experiments/task8a_review.tsv")


def ledger(plan, old, new, dest):
    before = {identity(r): r for r in old}
    after = {identity(r): r for r in new}
    require(set(after) == set(map(identity, plan)), "changed candidate set")
    result = []
    for r in plan:
        key = identity(r)
        x = after[key]
        if key in before:
            prior = before[key]
            group = (prior["evidence"] if prior["status"] == "exact"
                     else prior["status"].split(",")[0].split(":")[-1])
        else:
            group = "ido" if x["compiler"] == "ido" else "guided"
        proof = x["evidence"]
        result.append([*key, r["bytes"], r["tier"], r["profile"], group,
                       x["status"], x["mode"], proof, int(proof in ACCEPTED),
                       ",".join(x.get("pointer_offsets", [])) or "-",
                       ",".join(x.get("stores", [])) or "-"])
    write(dest, "scope entry bytes tier profile prior status mode evidence accepted pointer_rom store_pc", result)


def replay(root, args):
    # Never expose newly promoted bodies or their own boundaries to the trial.
    archive = subprocess.check_output(["git", "archive", BASE, "config", "src", "tools", "experiments"])
    with tarfile.open(fileobj=io.BytesIO(archive)) as tar:
        tar.extractall(root, filter="data")
    env = dict(os.environ)
    for key, path in (("MK_GCC", ".toolchain"), ("IDO", ".toolchain/ido/cc")):
        env[key] = str(Path(env.get(key, path)).resolve())

    def run(script, *params):
        subprocess.run([sys.executable, script, *params], cwd=root, env=env, check=True)

    rom = read_rom(args.rom)
    run("tools/census.py", args.rom)
    run("tools/frontier.py", args.rom)
    live = {identity(r): r for r in rows(root / "build/frontier.tsv")}
    plan = rows(REVIEW)
    scale = root / "build/scale"
    for r in plan:
        scope, entry = identity(r)
        v = live[scope, entry]
        require((r["bytes"], r["tier"]) == (v["bytes"], v["tier"]), (scope, entry))
        folder = scale / f"{scope}_{entry}"
        folder.mkdir(parents=True)
        asm = export(rom, scope, int(entry, 16), int(r["bytes"]), "func_" + entry)
        (folder / "input.s").write_text(asm)
    write(scale / "live-all.tsv", "scope entry bytes tier profile best",
          [[*identity(r), r["bytes"], r["tier"], r["profile"], 0] for r in plan])

    def measure(script):
        run(script, args.rom, args.m2c, "-j", str(args.j))
        return json.loads((root / "build/promote/results.json").read_text())

    old = measure("tools/promote.py")
    for h in ("actors.h", "action_view.h", "sequence.h"):
        shutil.copyfile(Path("src/n64/include") / h, root / "src" / h)
    new = measure(Path("tools/promote.py").resolve())
    dest = OUT / REVIEW.name
    ledger(plan, old, new, dest)
    require(dest.read_bytes() == REVIEW.read_bytes(), f"review drift: compare {dest} with {REVIEW}")
    print("Task 8A review reproduced")


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("rom", type=Path)
    p.add_argument("m2c", type=Path)
    p.add_argument("-j", type=int, default=4)
    a = p.parse_args()
    a.rom, a.m2c = a.rom.resolve(), a.m2c.resolve()
    OUT.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=OUT) as d:
        replay(Path(d), a)
