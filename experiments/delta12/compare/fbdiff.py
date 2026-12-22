#!/usr/bin/env python3
"""Compare two 320x240 RGBA5551 framebuffers pixel by pixel.

Reports exact agreement, the largest per-channel difference in 5-bit units,
coverage disagreement (one side has the clear colour, the other does not)
and per-object agreement inside caller-supplied boxes. Writes JSON and,
optionally, a difference image (white = coverage, red scale = colour).

  python3 experiments/delta12/compare/fbdiff.py reference.rgba5551 candidate.rgba5551 \
      [--clear 0x0001] [--box name:x0,y0,x1,y1 ...] [--image diff.png] [--json out.json]
"""
import argparse
import json
import struct
from pathlib import Path

W, H = 320, 240


def pixels(path):
    return struct.unpack(">%dH" % (W * H), Path(path).read_bytes()[: W * H * 2])


def channels(c):
    return c >> 11 & 31, c >> 6 & 31, c >> 1 & 31, c & 1


def compare(ref, cand, clear, boxes=()):
    out = {"pixels": W * H, "exact": 0, "coverage_mismatch": 0, "max_channel_delta": 0,
           "within_1": 0, "boxes": {}}
    per_box = {name: {"pixels": 0, "exact": 0, "coverage_mismatch": 0, "max_channel_delta": 0}
               for name, _ in boxes}
    diff = []
    for i, (a, b) in enumerate(zip(ref, cand)):
        x, y = i % W, i // W
        cov = (a == clear) != (b == clear)
        delta = 0 if cov else max(abs(p - q) for p, q in zip(channels(a)[:3], channels(b)[:3]))
        out["exact"] += a == b
        out["coverage_mismatch"] += cov
        out["within_1"] += (not cov) and delta <= 1
        out["max_channel_delta"] = max(out["max_channel_delta"], delta)
        for name, (x0, y0, x1, y1) in boxes:
            if x0 <= x < x1 and y0 <= y < y1:
                s = per_box[name]
                s["pixels"] += 1
                s["exact"] += a == b
                s["coverage_mismatch"] += cov
                s["max_channel_delta"] = max(s["max_channel_delta"], delta)
        diff.append((255, 255, 255) if cov else (min(255, delta * 32), 0, 0))
    for name, (x0, y0, x1, y1) in boxes:
        per_box[name]["block4_mean_abs"] = round(block_mean_abs(ref, cand, x0, y0, x1, y1), 3)
    out["boxes"] = per_box
    return out, diff


def block_mean_abs(ref, cand, x0, y0, x1, y1):
    """Mean |difference| of 4x4 block averages, in 5-bit units, over the box.

    Ordered dither moves single pixels by a unit but cancels within a block,
    so this separates dither from colour, filtering and coverage differences.
    """
    total, blocks = 0.0, 0
    for by in range(y0, y1 - 3, 4):
        for bx in range(x0, x1 - 3, 4):
            for ch in range(3):
                a = sum(channels(ref[(by + j) * W + bx + i])[ch] for j in range(4) for i in range(4))
                b = sum(channels(cand[(by + j) * W + bx + i])[ch] for j in range(4) for i in range(4))
                total += abs(a - b) / 16
                blocks += 1
    return total / blocks if blocks else 0.0


def parse_box(text):
    name, coords = text.split(":")
    return name, tuple(int(v) for v in coords.split(","))


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("reference", type=Path)
    ap.add_argument("candidate", type=Path)
    ap.add_argument("--clear", type=lambda s: int(s, 0), default=0x0001)
    ap.add_argument("--box", type=parse_box, action="append", default=[])
    ap.add_argument("--image", type=Path)
    ap.add_argument("--json", type=Path)
    args = ap.parse_args()
    result, diff = compare(pixels(args.reference), pixels(args.candidate), args.clear, args.box)
    text = json.dumps(result, indent=1)
    print(text)
    if args.json:
        args.json.write_text(text + "\n")
    if args.image:
        from PIL import Image
        img = Image.new("RGB", (W, H))
        img.putdata(diff)
        img.resize((W * 2, H * 2), Image.NEAREST).save(args.image)


if __name__ == "__main__":
    main()
