"""Hill-climb the statement order of one source window against the ROM.

Diagnostic only. Moves one line of the window to a new position per step,
keeps the move when tools/workbench.py check reports no more edits, and
stops on an exact match. Every candidate is still a complete C file that the
period compiler built and the linked bytes were compared at the stock address,
so an exact result needs no further trust in this script. Semantics are not
checked: a reordered window must still be reviewed (or must match, which shows
the compiled code is the original's).

    python3 tools/order_search.py overlay_wind 802F2DA8 802F360C FILE \
        --first '    dx0 = 0xE;' --last '    func_80001F8C(0x19' \
        --ld LINKS --seed 1 --steps 2000 --out build/order_search

The window is the lines from the first line that starts with --first up to,
not including, the first later line that starts with --last.
"""
import argparse
import random
import re
import subprocess
import sys
from pathlib import Path


def main():
    p = argparse.ArgumentParser()
    p.add_argument("scope")
    p.add_argument("start")
    p.add_argument("end")
    p.add_argument("file", type=Path)
    p.add_argument("--first", required=True)
    p.add_argument("--last", required=True)
    p.add_argument("--ld")
    p.add_argument("--seed", type=int, default=1)
    p.add_argument("--steps", type=int, default=1000)
    p.add_argument("--out", type=Path, default=Path("build/order_search"))
    a = p.parse_args()

    lines = a.file.read_text().splitlines(keepends=True)
    i = next(n for n, l in enumerate(lines) if l.startswith(a.first))
    j = next(n for n, l in enumerate(lines) if n > i and l.startswith(a.last))
    pre, window, post = lines[:i], lines[i:j], lines[j:]
    work = a.out / f"seed{a.seed}"
    work.mkdir(parents=True, exist_ok=True)

    def score(cand):
        path = work / "candidate.c"
        path.write_text("".join(pre + cand + post))
        cmd = [sys.executable, "tools/workbench.py", "check", a.scope, a.start, a.end,
               str(path), "--dir", str(work / "check")]
        if a.ld:
            cmd += ["--ld", a.ld]
        out = subprocess.run(cmd, capture_output=True, text=True).stdout
        if "EXACT" in out:
            return 0
        m = re.search(r"edits (\d+)", out)
        return int(m[1]) if m else 10**9

    rng = random.Random(a.seed)
    best = score(window)
    print(f"start {best}", flush=True)
    for step in range(a.steps):
        if best == 0:
            break
        cand = window[:]
        cand.insert(rng.randrange(len(cand)), cand.pop(rng.randrange(len(cand))))
        s = score(cand)
        if s <= best:
            if s < best:
                print(f"step {step}: {s}", flush=True)
            best, window = s, cand
    result = work / f"best_{best}.c"
    result.write_text("".join(pre + window + post))
    print(f"best {best}: {result}")
    return 0 if best == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
