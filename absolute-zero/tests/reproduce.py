"""Developer-only. Check a local diagnostic against the regular stage probe.

    python3 reproduce.py REPORT BUILD/probe CLEAN.z64 [--roster CHARACTERS]
        [--incident failure|crash|standalone] [--seed SEED] [--options RULES] [--lives N]

Use the same revision, user-supplied game, packages, rules and optional
seed. A match compares the existing ordered scalar digest before each
attempt, not every byte or the outcome of the final attempt.
"""
import argparse
from itertools import groupby
from pathlib import Path
import re
import subprocess
import sys


def section(report, name):
    if report.stat().st_size > 192 * 1024:
        raise ValueError("oversized report")
    parts = re.split(r"^--- (\w+\.\w+) ---\n", report.read_text(), flags=re.M)
    sections = dict(zip(parts[1::2], parts[2::2]))
    text = parts[0] if name == "standalone" or not sections else sections.get(name + ".txt", "")
    if not text.startswith("Byward diagnostics 1\n"):
        raise ValueError("missing incident or unsupported format")
    return text


def reproduce(args):
    text = section(args.report, args.incident)
    setup = re.search(r"^start mode=(\w+) stage=(\d+) retry=(\d+) difficulty=([0-4]) resume=([01]) "
                      r"fighter=([a-z0-9_-]+) rival=([a-z0-9_-]+)$", text, re.M)
    header = re.search(r"^phase=\w+ hz=30 rows=(\d+) runs=(\d+) truncated=([01])$", text, re.M)
    if not setup or not header:
        raise ValueError("no campaign setup")
    mode, stage, retry, level, resume, fighter, rival = setup.groups()
    rows = re.findall(r"^tick (\d{10}) ([0-9a-f]{4}) ([0-9a-f]{8})$", text, re.M)
    if not 0 < len(rows) <= 600 or len(rows) != int(header[1]):
        raise ValueError("missing or incomplete input history")
    if mode not in ("stock", "story", "randomizer") or resume != "0":
        raise ValueError("needs original mode, save or server state")
    if int(stage) > 10 or int(retry) > 10:
        raise ValueError("invalid entry")
    prefix = re.findall(r"^run (\d{10}) ([0-9a-f]{4})$", text, re.M)
    offset = sum(int(n) for n, _ in prefix)
    if len(prefix) != int(header[2]) or len(prefix) > 896 or offset > 36000 or any(int(n) < 1 for n, _ in prefix):
        raise ValueError("invalid or too long for automated reproduction")
    if header[3] != "0" or any(int(row[0]) != i + 1 + offset for i, row in enumerate(rows)):
        raise ValueError("needs earlier inputs or matching checkpoint state")
    runs = [f"{int(n)}:{pad}" for n, pad in prefix]
    runs.extend(f"{len(list(g))}:{pad}" for pad, g in groupby(row[1] for row in rows))
    cmd = [args.probe.resolve(), args.rom.resolve(), "--stage", stage, "--retry", retry,
           "--difficulty", level, "--digests", "1", "--run", ",".join(runs)]
    if mode == "randomizer":
        if not args.seed:
            raise ValueError("provide the private seed and matching --options")
        cmd.extend(["--seed", args.seed, "--options", args.options])
        if args.lives is not None:
            cmd.extend(["--lives", str(args.lives)])
    elif mode == "story":
        cmd.extend(["--seed", "unused", "--options", "tale"])
    for flag, name in (("--character", fighter), ("--rival", rival)):
        if name == "stock":
            continue
        if name == "custom" or not args.roster:
            raise ValueError("needs the original local character packages")
        cmd.extend([flag, args.roster.resolve() / name])
    result = subprocess.run(cmd, capture_output=True, text=True, timeout=180)
    got = re.findall(r"^tick (\d{10}) ([0-9a-f]{4}) ([0-9a-f]{8})$", result.stdout, re.M)
    for i, row in enumerate(rows, offset):
        if i >= len(got) or got[i] != row:
            raise ValueError(f"first input or pre-step state difference at tick {i + 1}")
    print(f"{offset + len(rows)} inputs, {len(rows)} pre-step digests matched")
    if result.returncode:
        print(result.stderr.strip(), file=sys.stderr)
        return 1
    if f"steps {offset + len(rows)} " not in result.stdout:
        raise ValueError("probe did not finish")
    print("Last input completed on this build")
    return 0


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("report", type=Path)
    p.add_argument("probe", type=Path)
    p.add_argument("rom", type=Path)
    p.add_argument("--roster", type=Path)
    p.add_argument("--incident", choices=("failure", "crash", "standalone"), default="failure")
    p.add_argument("--seed")
    p.add_argument("--options", default="none")
    p.add_argument("--lives", type=int, choices=range(1, 11), help="Randomizer starting lives")
    args = p.parse_args()
    try:
        return reproduce(args)
    except subprocess.TimeoutExpired:
        p.error("reproduction timed out")
    except (ValueError, OSError) as problem:
        p.error(str(problem))


if __name__ == "__main__":
    sys.exit(main())
