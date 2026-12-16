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

The unmodified file is scored first. If that baseline can't be scored (no
result line, for example because the ROM, toolchain or a linker input is
missing), the search stops at once and prints the checker's output. Later
candidates that fail to compile or link are skipped.
"""
import argparse
import random
import re
import subprocess
import sys
from pathlib import Path

RESULT = re.compile(r"^\S+: (EXACT|diff) .*?edits (\d+)", re.M)


def parse(out):
    """(edits, not_exact) from one workbench check result line, else None.

    Only an explicit EXACT counts as a match: a `diff` line can report
    edits 0 when differing bytes disassemble to the same text (two jal
    targets both print as `jal <target>`), so it sorts after EXACT.
    """
    m = RESULT.search(out)
    if not m:
        return None
    return int(m[2]), int(m[1] != "EXACT")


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
    p.add_argument("--workbench", default="tools/workbench.py", help=argparse.SUPPRESS)
    a = p.parse_args()

    lines = a.file.read_text().splitlines(keepends=True)
    i = next(n for n, l in enumerate(lines) if l.startswith(a.first))
    j = next(n for n, l in enumerate(lines) if n > i and l.startswith(a.last))
    pre, window, post = lines[:i], lines[i:j], lines[j:]
    work = a.out / f"seed{a.seed}"
    work.mkdir(parents=True, exist_ok=True)

    def check(cand):
        path = work / "candidate.c"
        path.write_text("".join(pre + cand + post))
        cmd = [sys.executable, a.workbench, "check", a.scope, a.start, a.end,
               str(path), "--dir", str(work / "check")]
        if a.ld:
            cmd += ["--ld", a.ld]
        r = subprocess.run(cmd, capture_output=True, text=True)
        return parse(r.stdout), r

    best, r = check(window)
    if best is None:
        sys.stderr.write(r.stdout + r.stderr)
        sys.stderr.write(f"order_search: baseline could not be scored (exit {r.returncode})\n")
        return 2
    print(f"start {best[0]} edits{'' if best[1] else ' EXACT'}", flush=True)
    rng = random.Random(a.seed)
    for step in range(a.steps):
        if best == (0, 0):
            break
        cand = window[:]
        cand.insert(rng.randrange(len(cand)), cand.pop(rng.randrange(len(cand))))
        s, _ = check(cand)
        if s is not None and s <= best:
            if s < best:
                print(f"step {step}: {s[0]} edits{'' if s[1] else ' EXACT'}", flush=True)
            best, window = s, cand
    exact = best == (0, 0)
    result = work / ("exact.c" if exact else f"best_{best[0]}.c")
    result.write_text("".join(pre + window + post))
    print(f"{'EXACT' if exact else f'best {best[0]} edits'}: {result}")
    return 0 if exact else 1


if __name__ == "__main__":
    sys.exit(main())
