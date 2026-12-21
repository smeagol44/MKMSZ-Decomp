#!/usr/bin/env python3
"""Summarise cadence logs from tools/bizhawk/cadence.lua or tools/runtime/cadence.c.

    python3 tools/cadence_trace.py LOG.csv [LOG.csv ...]
    python3 tools/cadence_trace.py --demo STAGE LOG.csv LOG.csv [...]

The input is one line per retrace. A dispatch is seen when the retrace counter
stops rising. Its period is the number of lines since the one before, so the
result does not depend on where in the frame the logger samples. A log says
what one emulator or console did on one route and nothing more.
"""

import argparse
import csv
from collections import Counter

from prism_interpolate import integrate

FIELDS = ("frame", "extra", "mode", "state", "stage", "demo", "demo_index", "draw", "clock",
          "x", "y", "z", "vx", "vy", "action", "random", "stream")


def load(path):
    with open(path, encoding="utf-8", newline="") as f:
        reader = csv.DictReader(line for line in f if not line.startswith("#"))
        if tuple(reader.fieldnames or ()) != FIELDS:
            raise ValueError(f"{path}: not a cadence log")
        rows = [{k: int(v) for k, v in row.items()} for row in reader]
    for a, b in zip(rows, rows[1:]):
        if b["frame"] != a["frame"] + 1:
            raise ValueError(f"{path}: gap after frame {a['frame']}")
    return rows


def segments(rows, shortest=60):
    """Runs of one (state, stage, demo, mode), at least `shortest` retraces long."""
    out, start = [], 0
    key = lambda r: (r["state"], r["stage"], r["demo"], r["mode"])
    for i in range(1, len(rows) + 1):
        if i == len(rows) or key(rows[i]) != key(rows[start]):
            if i - start >= shortest:
                out.append((key(rows[start]), rows[start:i]))
            start = i
    return out


def dispatches(rows):
    """Lines on which a dispatch is first visible."""
    return [i for i in range(1, len(rows)) if rows[i]["extra"] <= rows[i - 1]["extra"]]


def periods(rows):
    seen = dispatches(rows)
    return Counter(b - a for a, b in zip(seen, seen[1:]))


def movement(rows):
    """(moves that equal the draw-pass law, other moves) of the player along x."""
    seen = [rows[i] for i in dispatches(rows)]
    law = other = 0
    for a, b in zip(seen, seen[1:]):
        if a["vx"] == b["vx"] and b["draw"]:      # velocity steady across the pass
            if abs(b["x"] - a["x"] - integrate(b["vx"])) <= 6:
                law += 1
            else:
                other += 1
    return law, other


def demo(rows, stage):
    """First playback of a stage's demo, keyed by tape position."""
    out = {}
    for r in rows:
        if r["demo"] == 1 and r["stage"] == stage and r["demo_index"] > 0:
            if out and r["demo_index"] < max(out):
                break
            out.setdefault(r["demo_index"], r)
    return out


def divergence(a, b, limit=256):
    """First tape position at which the player is over `limit` units apart, or None."""
    for i in sorted(set(a) & set(b)):
        if abs(a[i]["x"] - b[i]["x"]) > limit or a[i]["action"] != b[i]["action"]:
            return i
    return None


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("logs", nargs="+")
    parser.add_argument("--demo", type=int, metavar="STAGE", help="compare one stage's demo")
    args = parser.parse_args()
    logs = [(path, load(path)) for path in args.logs]
    if args.demo is None:
        for path, rows in logs:
            print(f"{path}: {len(rows)} retraces")
            for (state, stage, playing, mode), part in segments(rows):
                law, other = movement(part)
                print(f"  state {state:#04x} stage {stage} demo {playing} mode {mode}: "
                      f"{len(part)} retraces, retraces per dispatch "
                      f"{dict(sorted(periods(part).items()))}, moves by the law {law}, other {other}")
        return
    tapes = [(path, demo(rows, args.demo)) for path, rows in logs]
    for path, tape in tapes:
        if not tape:
            print(f"{path}: demo not seen")
            continue
        last = tape[max(tape)]
        print(f"{path}: tape {min(tape)} to {max(tape)}, end x {last['x'] / 256:.0f} "
              f"action {last['action']:#x}, first divergence from {tapes[0][0]}: "
              f"{divergence(tapes[0][1], tape)}")


if __name__ == "__main__":
    main()
