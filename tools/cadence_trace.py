#!/usr/bin/env python3
"""Summarise cadence logs from tools/bizhawk/cadence.lua or tools/runtime/cadence.c.

    python3 tools/cadence_trace.py LOG.csv [LOG.csv ...]
    python3 tools/cadence_trace.py --demo STAGE LOG.csv LOG.csv [...]

The input is one line per retrace. A dispatch is inferred where the retrace
counter fails to rise between two drawn lines, and its period is the number of
lines since the one before. That holds for a drawn loop, which spins until the
counter reaches 2, wherever in the frame the logger samples. It is not proof of
a dispatch: a stalled retrace service looks the same, and an undrawn loop can
dispatch many times between two lines. Undrawn lines are therefore left out
and break the count. A log says what one emulator or console did on one route
and nothing more.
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
    """Lines on which the counter was inferred to have been reset, drawn lines only."""
    return [i for i in range(1, len(rows)) if rows[i]["draw"] and rows[i - 1]["draw"] and
            rows[i]["extra"] <= rows[i - 1]["extra"]]


def pairs(rows):
    """Neighbouring inferred dispatches with no undrawn line between them."""
    seen = dispatches(rows)
    return [(a, b) for a, b in zip(seen, seen[1:]) if all(r["draw"] for r in rows[a:b + 1])]


def periods(rows):
    return Counter(b - a for a, b in pairs(rows))


def movement(rows):
    """(moves that equal the draw-pass law, moves sampled mid-loop, other moves) along x.

    A sample between a dispatch and its draw pass shows no move, then a double
    one. Both must be valid samples, next to each other, at one velocity."""
    law = split = other = 0
    late = None                      # (line, velocity) of a pass that had not moved yet
    for i, j in pairs(rows):
        a, b = rows[i], rows[j]
        if a["vx"] != b["vx"]:       # no single velocity for this pass
            late = None
            continue
        moved, want = b["x"] - a["x"], integrate(b["vx"])
        if abs(moved - want) <= 6:
            law, late = law + 1, None
        elif late == (i, b["vx"]) and abs(moved - 2 * want) <= 12:
            split, other, late = split + 2, other - 1, None   # reclassify the first one too
        else:
            other += 1
            late = (j, b["vx"]) if moved == 0 else None
    return law, split, other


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
                law, split, other = movement(part)
                print(f"  state {state:#04x} stage {stage} demo {playing} mode {mode}: "
                      f"{len(part)} retraces, retraces per dispatch "
                      f"{dict(sorted(periods(part).items()))}, moves by the law {law}, "
                      f"sampled mid-loop {split}, other {other}")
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
