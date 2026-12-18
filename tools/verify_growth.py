"""Compare a fresh mixed report with a retained report from an earlier tree."""
import argparse
import json
from collections import Counter
from pathlib import Path

from layout import OUT, layout, read_rom, require
from progress import report


def growth(previous, current):
    """Preserve entire earlier rows including both assembly fallbacks."""
    require(previous and current[:len(previous)] == previous, "earlier report changed")
    counts, sizes = Counter(), Counter()
    for row in current[len(previous):]:
        length = int(row["end"], 16) - int(row["start"], 16)
        require(row["exact"] and row["status"] == "match" and
                length == row["expected"] == row["emitted"] and length > 0, row)
        counts[row["scope"]] += 1
        sizes[row["scope"]] += length
    return counts, sizes


def check_digests(lines, current):
    expected = {r["scope"] + "/" + r["name"]: r["sha256"] for r in current if r["exact"]}
    pairs = [tuple(reversed(line.split())) for line in lines]
    require(len(pairs) == len(expected) and dict(pairs) == expected, "digest manifest differs")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("previous", type=Path, help="saved functions-O2.json")
    parser.add_argument("--points", type=int, default=0, help="minimum percentage point gain")
    args = parser.parse_args()
    require(args.points >= 0, "negative target")
    total = sum(r.end - r.start for r in layout()[0] if r.role in ("cpu", "asm"))
    require(total == 811908, "mapped CPU denominator changed")
    # Validate all three images and use the stock mixed image to verify each
    # interval, disjointness, scope and producer totals via the normal report.
    for name in ("asm", "external", "mixed"):
        rom = read_rom(OUT / (name + ".z64"))
    report(rom)
    current = json.loads((OUT / "functions-O2.json").read_text())
    check_digests(Path("config/matches.sha256").read_text().splitlines(), current)
    counts, sizes = growth(json.loads(args.previous.read_text()), current)
    for bank in sorted(counts):
        print(f"{bank:<20} {counts[bank]:4} functions  {sizes[bank]:7,} bytes")
    added = sum(sizes.values())
    print(f"Added {sum(counts.values())} exact functions, {added:,} bytes, "
          f"{100 * added / total:.4f} percentage points")
    require(100 * added >= total * args.points, "growth target missed")


if __name__ == "__main__":
    main()
