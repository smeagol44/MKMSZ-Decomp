"""Measure how much recovered audio C the WESS library of byward/audio reuses.

Counts the matched audio functions by layer, the holes still in assembly,
the functions that absolute-zero/tests compares with the library, the routines
mirrored there by address, and whether each audio unit even parses for a 64-bit host
with its production headers. Needs only the checkout and a C compiler.

    python3 tools/native_audio_reuse.py [--cc cc]
"""
import argparse
import csv
import re
import subprocess
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LAYERS = [("platform glue: DMA, frames, boot settings", 0x8007CC04, 0x8007DD54),
          ("WESS sequencer and drivers", 0x8007DD54, 0x80088D00),
          ("software synthesizer", 0x80088D00, 0x80093000)]


def rows():
    with (ROOT / "config/functions.tsv").open(encoding="utf-8") as f:
        for r in csv.DictReader(f, delimiter="\t"):
            if r["scope"] == "global" and (r["unit"].startswith("audio") or "wess" in r["name"]
                                           or r["name"].startswith("synth")):
                yield r


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--cc", default="cc")
    args = parser.parse_args()
    audio = [r for r in rows() if LAYERS[0][1] <= int(r["start"], 16) < LAYERS[-1][2]]
    native = "\n".join(p.read_text(encoding="utf-8") for p in (ROOT / "byward/audio").glob("*.c"))
    projected = set(re.findall(r'"(\w+)": \("([0-9A-F]{8})"', (ROOT / "absolute-zero/tests/project_audio.py").read_text()))
    mirrored = set(re.findall(r"\b(8[0-9A-F]{7})\b", native))
    print("| Layer | Matched functions | Bytes | Mirrored by address | Compared unchanged |")
    print("|---|---:|---:|---:|---:|")
    for name, lo, hi in LAYERS:
        part = [r for r in audio if lo <= int(r["start"], 16) < hi]
        size = sum(int(r["end"], 16) - int(r["start"], 16) for r in part)
        mirror = sum(r["start"] in mirrored for r in part)
        project = sum((r["name"], r["start"]) in projected for r in part)
        print(f"| {name} | {len(part)} | {size:,} | {mirror} | {project} |")
    starts = sorted(audio, key=lambda r: int(r["start"], 16))
    holes = [(int(a["end"], 16), int(b["start"], 16)) for a, b in zip(starts, starts[1:])
             if 16 < int(b["start"], 16) - int(a["end"], 16) and LAYERS[1][1] <= int(a["end"], 16) < LAYERS[1][2]]
    print("\nWESS ranges still in assembly:", ", ".join(f"{a:08X}-{b:08X} ({b - a} bytes)" for a, b in holes))

    units = sorted({p for p in (ROOT / "src/n64/resident/audio").rglob("*.c")})
    result = Counter()
    for unit in units:
        run = subprocess.run([args.cc, "-std=gnu89", "-fsyntax-only", "-w", "-m64",
                              "-I", str(ROOT / "src/n64/include"), str(unit)], capture_output=True, text=True)
        if run.returncode == 0:
            result["parses"] += 1
        elif re.search(r"check_\w+.*negative|size of array .check_", run.stderr):
            result["32-bit layout assertion"] += 1
        else:
            result["other error"] += 1
    print(f"\n64-bit host parse of {len(units)} audio units:",
          ", ".join(f"{k} {v}" for k, v in sorted(result.items())))
    casts = [u for u in units if re.search(r"\(unsigned\)\s*(track|current)->(stream|command)|\(unsigned\)\(field_800A80A0", u.read_text())]
    print(f"Units that store stream addresses in 32-bit integers: {len(casts)}")


if __name__ == "__main__":
    main()
