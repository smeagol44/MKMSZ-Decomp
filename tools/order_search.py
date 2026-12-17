"""Hill-climb the statement order of one source window against the ROM.

Diagnostic only. Moves one line of the window to a new position per step,
keeps the move when tools/workbench.py check reports no more edits, and
stops on an exact match. Every candidate is still a complete C file that the
period compiler built and the linked bytes were compared at the stock address,
so an exact result needs no further trust in this script. Semantics are not
checked. Review source and boundaries independently even on an exact match.

With --join-prefix N, replace the random walk with a deterministic sweep.
Start the window immediately after a simple braced if/else. Try placing the
first 1..N assignments inside both arms. Also try regrouping separated
constant member stores with their records, before this duplication. Even
a worse intermediate can lead to an exact result.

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


# Deliberately limited to one-line assignments in the project's C style.
ASSIGN = re.compile(r"([a-zA-Z_]\w*)(?:\.(\w+)|->\w+)?(?:\[\w+\])? = ([^;{}]+);")
CONSTANT = re.compile(r"-?(?:0[xX][0-9a-fA-F]+|[0-9]+)[uUlL]*")


def grouped_stores(window):
    """Reunite delayed constant stores without moving intervening locals."""
    result = []
    latest = None
    positions = {}
    for line in window:
        match = ASSIGN.fullmatch(line.strip())
        if match and match[2]:
            record = match[1]
            if record in positions and record != latest and CONSTANT.fullmatch(match[3]):
                dest = positions[record] + 1
                result.insert(dest, line)
                for key, pos in positions.items():
                    if pos >= dest:
                        positions[key] += 1
                positions[record] = dest
                continue
            latest = record
            positions[record] = len(result)
        result.append(line)
    return result


def join_trials(pre, window, limit):
    """Yield complete alternative prefixes and windows at a simple join."""
    indent = window[0][:len(window[0]) - len(window[0].lstrip())]
    if not all(line.startswith(indent) and ASSIGN.fullmatch(line[len(indent):].rstrip())
               and not re.search(r"\w\s*\(", line)
               for line in window):
        raise ValueError("join window must contain only one-line assignments")
    if not pre or pre[-1].rstrip() != indent + "}":
        raise ValueError("start the window just after a braced if/else")
    # Simple arms avoid capturing block-local declarations or labels.
    i = len(pre) - 2
    for end in ("} else {", "if"):
        while i >= 0 and pre[i].startswith(indent + "    ") and ASSIGN.fullmatch(pre[i].strip()):
            i -= 1
        if i < 0 or not pre[i].startswith(indent + end):
            raise ValueError("expected a simple if/else with assignment-only arms")
        if end == "} else {":
            if pre[i].rstrip() != indent + end:
                raise ValueError("expected a braced else")
            split = i
            i -= 1
    if not re.fullmatch(r"if \(.*\) \{", pre[i].strip()):
        raise ValueError("expected a braced if")
    grouped = grouped_stores(window)
    for label, lines in (("original", window), ("grouped", grouped)):
        if label == "grouped":
            if lines == window:
                continue
            yield label, pre, lines
        for n in range(1, min(limit, len(lines)) + 1):
            copied = ["    " + line for line in lines[:n]]
            prefix = pre[:split] + copied + pre[split:-1] + copied + pre[-1:]
            yield f"{label} prefix {n}", prefix, lines[n:]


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
    p.add_argument("--join-prefix", type=int, metavar="N",
                   help="sweep up to N shared assignments instead of random moves")
    p.add_argument("--out", type=Path, default=Path("build/order_search"))
    p.add_argument("--workbench", default="tools/workbench.py", help=argparse.SUPPRESS)
    a = p.parse_args()

    lines = a.file.read_text().splitlines(keepends=True)
    i = next(n for n, l in enumerate(lines) if l.startswith(a.first))
    j = next(n for n, l in enumerate(lines) if n > i and l.startswith(a.last))
    pre, window, post = lines[:i], lines[i:j], lines[j:]
    work = a.out / f"seed{a.seed}"
    work.mkdir(parents=True, exist_ok=True)

    def check(prefix, cand):
        path = work / "candidate.c"
        path.write_text("".join(prefix + cand + post))
        cmd = [sys.executable, a.workbench, "check", a.scope, a.start, a.end,
               str(path), "--dir", str(work / "check")]
        if a.ld:
            cmd += ["--ld", a.ld]
        r = subprocess.run(cmd, capture_output=True, text=True)
        return parse(r.stdout), r

    best, r = check(pre, window)
    if best is None:
        sys.stderr.write(r.stdout + r.stderr)
        sys.stderr.write(f"order_search: baseline could not be scored (exit {r.returncode})\n")
        return 2
    print(f"start {best[0]} edits{'' if best[1] else ' EXACT'}", flush=True)

    def trials():
        if a.join_prefix is not None:
            if a.join_prefix < 1:
                p.error("--join-prefix must be positive")
            try:
                yield from join_trials(pre, window, a.join_prefix)
            except ValueError as error:
                p.error(str(error))
            return
        rng = random.Random(a.seed)
        for step in range(a.steps):
            cand = window[:]
            cand.insert(rng.randrange(len(cand)), cand.pop(rng.randrange(len(cand))))
            yield f"step {step}", pre, cand

    for label, prefix, cand in trials():
        if best == (0, 0):
            break
        s, _ = check(prefix, cand)
        if s is not None and s <= best:
            if s < best:
                checkpoint = work / "checkpoint.tmp"
                checkpoint.write_text("".join(prefix + cand + post))
                checkpoint.replace(work / "checkpoint.c")
                print(f"{label}: {s[0]} edits{'' if s[1] else ' EXACT'}", flush=True)
            best, pre, window = s, prefix, cand
    exact = best == (0, 0)
    result = work / ("exact.c" if exact else f"best_{best[0]}.c")
    result.write_text("".join(pre + window + post))
    print(f"{'EXACT' if exact else f'best {best[0]} edits'}: {result}")
    return 0 if exact else 1


if __name__ == "__main__":
    sys.exit(main())
