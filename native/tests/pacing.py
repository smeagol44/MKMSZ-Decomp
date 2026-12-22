"""Validate one CSV or capture a comparable sweep of the installed app."""
import argparse
import csv
import math
from pathlib import Path
import subprocess


def analyze(log, replay=False):
    with log.open(newline="") as f:
        rows = list(csv.DictReader(f))
    if len(rows) < 2:
        raise ValueError(f"{log}: need at least two frames")
    prev = 0
    for i, row in enumerate(rows):
        t = int(row["submit_ns"])
        if (t <= prev or int(row["interval_ns"]) != (t-prev if i else 0)
                or int(row["tick"]) != int(row["sample_ns"]) * 30 // 10**9
                or not 0 <= float(row["alpha"]) < 1):
            raise ValueError(f"{log}: invalid pacing row {i}")
        prev = t
    if replay and (rows[-1]["digest"] != "a7755c63" or rows[-1]["tick"] != "90"
                   or int(rows[-1]["late"])):
        raise ValueError(f"{log}: incomplete replay")
    # Include stalls. The first frame has no preceding interval.
    ms = sorted(int(r["interval_ns"]) / 1e6 for r in rows[1:])
    fps = 1000 * len(ms) / sum(ms)
    p95 = ms[math.ceil(.95 * len(ms)) - 1]
    p99 = ms[math.ceil(.99 * len(ms)) - 1]
    print(f"{log.name}: {len(rows)} frames, {fps:.2f} submissions/s, "
          f"p95 {p95:.2f} ms, p99 {p99:.2f} ms, max {max(ms):.2f} ms, "
          f"late {rows[-1]['late']}, trace {rows[-1]['digest']}", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("path", type=Path, help="CSV log, or executable with --sweep")
    parser.add_argument("--sweep", type=Path, help="output directory for compact replays")
    args = parser.parse_args()
    if args.sweep:
        args.sweep.mkdir(parents=True, exist_ok=True)
        for hz in (30, 60, 120, 144, 240, 0):
            log = args.sweep / f"cap-{hz}.csv"
            subprocess.run([str(args.path.resolve()), "--compact", "--replay", "--fps", str(hz),
                            "--log", str(log)], check=True, timeout=60)
            analyze(log, replay=True)
    else:
        analyze(args.path)
