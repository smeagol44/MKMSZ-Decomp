"""Render the README progress dashboard from reviewed manifests, without a ROM.

Run from any directory: python3 tools/progress_dashboard.py
After a verified milestone: python3 tools/progress_dashboard.py --record "Task 7" --pr 9
Commit the updated history and SVG together. --check detects stale artwork.
"""
import argparse
import csv
import math
import os
from pathlib import Path
from xml.sax.saxutils import escape

from layout import layout, rows
from progress_treemap import collect, render as render_treemap

ROOT = Path(__file__).resolve().parents[1]
HISTORY = ROOT / "docs/progress-history.tsv"
SVG = ROOT / "docs/progress.svg"
TREEMAP = ROOT / "docs/progress-treemap.svg"
FIELDS = ("milestone", "functions", "matching_bytes", "mapped_cpu_bytes", "pr")


def current():
    os.chdir(ROOT)
    matches = [r for r in rows("config/functions.tsv") if r["status"] == "match"]
    # Scoped intervals must not overlap; overlay VMAs are intentionally reused.
    scopes = {}
    for row in matches:
        a, b = int(row["start"], 16), int(row["end"], 16)
        if b <= a:
            raise ValueError("invalid matching extent")
        scopes.setdefault(row["scope"], []).append((a, b))
    for intervals in scopes.values():
        intervals.sort()
        if any(b > c for (_, b), (c, _) in zip(intervals, intervals[1:])):
            raise ValueError("overlapping matching extents")
    mapped = sum(r.end-r.start for r in layout()[0] if r.role in ("cpu", "asm"))
    return len(matches), sum(b-a for v in scopes.values() for a, b in v), mapped


def metrics(row):
    return tuple(int(row[k]) for k in FIELDS[1:4])


def label_width(text):
    return math.ceil(len(text) * 6.5)


def render(history, snapshot):
    n, size, total = snapshot
    if not 0 <= size <= total or total <= 0:
        raise ValueError("invalid byte coverage")
    series = [(r["milestone"], *metrics(r)) for r in history]
    if not series or series[-1][1:] != snapshot:
        series.append(("Current", *snapshot))
    pct = size / total * 100
    # Keep the history axis readable at small percentages; never extrapolate.
    top = max(2, math.ceil(max(s / t * 100 for _, _, s, t in series) / 2) * 2)
    x0, y0, w, h = 62, 320, 690, 132
    points = [(x0 + w*i//max(1, len(series)-1), y0-int(h*s/t*100/top))
              for i, (_, _, s, t) in enumerate(series)]
    out = [
        '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 800 386" role="img" aria-labelledby="title desc">',
        '<title id="title">MKMSZ matching C progress</title>',
        f'<desc id="desc">{pct:.4f}% of mapped CPU bytes, {n:,} matching functions. Historical milestones, not an estimate of time remaining.</desc>',
        '<rect x="1" y="1" width="798" height="384" rx="15" fill="#0d1826" stroke="#34495e"/>',
        '<g font-family="system-ui, sans-serif" fill="#e6edf5">',
        '<text x="32" y="34" font-size="13" letter-spacing="2" fill="#9fb3c8">MKMSZ / MATCHING DECOMPILATION</text>',
        f'<text x="32" y="82" font-size="42" font-weight="700" fill="#64d8ff">{pct:.4f}%</text>',
        f'<text x="768" y="58" text-anchor="end" font-size="20" font-weight="600">{n:,} functions</text>',
        f'<text x="768" y="82" text-anchor="end" font-size="15" fill="#9fb3c8">{size:,} / {total:,} mapped CPU bytes</text>',
        '<rect x="32" y="100" width="736" height="15" rx="7" fill="#2c3c50"/>',
        f'<rect x="32" y="100" width="{int(736*size/total)}" height="15" rx="7" fill="#64d8ff"/>',
        '<text x="32" y="139" font-size="12" fill="#9fb3c8">0%</text>',
        '<text x="768" y="139" text-anchor="end" font-size="12" fill="#9fb3c8">100%</text>',
        '<text x="32" y="173" font-size="16" font-weight="600">Progress by merged milestone</text>',
    ]
    for i in range(5):
        y = y0-h*i//4
        out.extend([
            f'<path d="M{x0} {y} H{x0+w}" stroke="#2c3c50" stroke-dasharray="3 5"/>',
            f'<text x="{x0-10}" y="{y+4}" text-anchor="end" font-size="11" fill="#9fb3c8">{top*i/4:g}%</text>',
        ])
    line = " ".join(f"{x},{y}" for x, y in points)
    out.append(f'<polygon points="{x0},{y0} {line} {points[-1][0]},{y0}" fill="#64d8ff" opacity="0.10"/>')
    out.append(f'<polyline points="{line}" fill="none" stroke="#64d8ff" stroke-width="3" stroke-linejoin="round"/>')
    right = 768
    final_left = right - label_width(series[-1][0])
    for i, ((label, _, s, t), (x, y)) in enumerate(zip(series, points)):
        # Keep milestone labels legible when the series grows.
        if len(series) > 9 and i not in (0, len(series)-1) and i % math.ceil(len(series)/8):
            continue
        # The final label ends at the right margin; drop any thinned-in label
        # that would reach it. Widths are a conservative 11 px sans estimate.
        if 0 < i < len(series)-1 and x + label_width(label)/2 + 8 > final_left:
            continue
        anchor, lx = ("end", right) if i == len(series)-1 else ("middle", x)
        out.extend([
            f'<circle cx="{x}" cy="{y}" r="4" fill="#64d8ff"/>',
            f'<text x="{x}" y="{y-9}" text-anchor="middle" font-size="11">{s/t*100:.2f}%</text>',
            f'<text x="{lx}" y="{y0+19}" text-anchor="{anchor}" font-size="11" fill="#9fb3c8">{escape(label)}</text>',
        ])
    out.extend([
        '<text x="32" y="365" font-size="12" fill="#9fb3c8">Reviewed matching C only • provisional mapped CPU denominator • external SDK excluded</text>',
        '</g>',
        '</svg>',
    ])
    return "\n".join(out)+"\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--record", metavar="MILESTONE")
    parser.add_argument("--pr", type=int)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    if args.check and args.record or args.pr is not None and not args.record:
        parser.error("use --check alone or --record with optional --pr")
    history = rows(HISTORY)
    snapshot = current()
    if args.record:
        if any(r["milestone"] == args.record for r in history):
            parser.error("milestone already recorded")
        if history and metrics(history[-1]) == snapshot:
            parser.error("latest milestone already has these metrics")
        history.append(dict(zip(FIELDS, (args.record, *snapshot, args.pr or ""))))
        with HISTORY.open("w", encoding="utf-8", newline="") as f:
            writer = csv.DictWriter(f, FIELDS, delimiter="\t", lineterminator="\n")
            writer.writeheader()
            writer.writerows(history)
    svg = render(history, snapshot)
    treemap = render_treemap(collect(), snapshot)
    if args.check:
        if SVG.read_text(encoding="utf-8") != svg:
            raise SystemExit("stale dashboard: run tools/progress_dashboard.py")
        if not TREEMAP.is_file() or TREEMAP.read_text(encoding="utf-8") != treemap:
            raise SystemExit("stale treemap: run tools/progress_dashboard.py")
    else:
        SVG.write_text(svg, encoding="utf-8")
        TREEMAP.write_text(treemap, encoding="utf-8")


if __name__ == "__main__":
    main()
