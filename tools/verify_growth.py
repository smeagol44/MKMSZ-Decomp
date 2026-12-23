"""Compare a fresh mixed report with a retained report from an earlier tree."""
import argparse
import json
import os
from collections import Counter
from pathlib import Path
import stat

from layout import OUT, digest, layout, read_rom, require
from native import records
from progress import report
from semantics import corrected, identity, migrations
from source_tree import regrouped, unit_migrations


# c4710c7, functions-O2.json from both mixed and external builds.
OMEGA6_SHA = "9c7ffbee566b8593a80bc1b30bc5e61f6341c40b648df5df122d0ba165f35974"


def protect_input(path):
    """Reject a build input that a subsequent recipe could unlink or overwrite."""
    path = Path(path)
    require(not path.absolute().is_relative_to(OUT.absolute()) and
            not path.resolve().is_relative_to(OUT.resolve()), f"keep {path} outside build/")
    if not path.exists() or not OUT.exists():
        return
    # Enumerate existing outputs, including nested compiler products. A
    # basename allowlist misses new writers. Follow directory links once
    # per directory identity and propagate errors from unreadable entries.
    source = path.stat()
    pending, visited = [OUT], set()
    while pending:
        folder = pending.pop()
        info = folder.stat()
        key = info.st_dev, info.st_ino
        if key in visited:
            continue
        visited.add(key)
        with os.scandir(folder) as entries:
            for item in entries:
                output = item.stat()
                require(not os.path.samestat(source, output), f"{path} aliases {item.path}")
                if stat.S_ISDIR(output.st_mode):
                    pending.append(Path(item.path))


def baseline(path, omega6):
    data = path.read_bytes()
    if omega6:
        require(digest(data) == OMEGA6_SHA, "expected the complete c4710c7 intake report")
    rows = json.loads(data)
    require(isinstance(rows, list) and rows, "empty or invalid baseline")
    return rows


def validate_rows(rows):
    """Check row consistency and disjointness within each overlay or resident scope."""
    require(isinstance(rows, list) and rows, "empty or invalid report")
    names, ends = set(), {}
    for row in sorted(rows, key=lambda r: int(r["start"], 16)):
        scope = row["scope"]
        key = scope, row["name"]
        require(key not in names, f"duplicate report identity {key}")
        names.add(key)
        start, end = int(row["start"], 16), int(row["end"], 16)
        require(ends.get(scope, 0) <= start < end <= 2**32 and start % 4 == end % 4 == 0,
                f"invalid or overlapping interval {key}")
        ends[scope] = end
        require(type(row["expected"]) is int and row["expected"] == end - start and
                type(row["emitted"]) is int and row["emitted"] >= 0, row)
        require(row["status"] in ("match", "nonmatch") and type(row["exact"]) is bool
                and row["exact"] == (row["status"] == "match"), row)
        if row["exact"]:
            require(row["emitted"] == row["expected"] and row.get("first_difference") is None
                    and row.get("linked_start", row["start"]) == row["start"], row)


# A previously compiled fallback has no entry in matches.sha256. Pin its
# complete earlier output as well as the independently verified stock digest.
# Keep these transitions one-way. A match can never be replaced.
PROMOTIONS = {
    "actor_list_insert": (
        "actors", "80024650", "800246D4", 88, 0,
        "a26f673aecc232f0ede26ba2deb5cd145c6c173a575592a7d82d4a3af6e97912",
        "2b2ec791fd1e6b6a3209e547b438ace7b9e9f8bef96cab872367320add143ab8"),
    "earth_boss_run": (
        "scene_pushes", "8006A594", "8006A798", 516, 36,
        "2acba9b7e996fe56a57b40f6d3ab3a766ba6e009c145e29d72f84f166b4cbe0d",
        "e8d3f1d36291e6b6313f3a082ad9ba8eadcf5620e81c126b94c2f7415ce62628"),
}


def promoted(row):
    name = row["name"]
    if name not in PROMOTIONS or row["exact"]:
        return None
    unit, start, end, emitted, diff, old, new = PROMOTIONS[name]
    size = int(end, 16) - int(start, 16)
    before = dict(scope="global", name=name, start=start, end=end, unit=unit,
                  compiler="gcc", expected=size, emitted=emitted, status="nonmatch",
                  first_difference=diff, exact=False, sha256=old)
    if row != before or type(row["first_difference"]) is not int:
        return None
    return dict(before, status="match", exact=True, emitted=size,
                first_difference=None, sha256=new)


def renamed(row, target, changes, corrections=None):
    """Allow only a reviewed, digest-pinned one-way change to the name field.

    A recorded correction also replaces an earlier descriptive name. The caller
    still compares the digest with the current report or digest manifest.
    """
    if row["name"] == target:
        return row
    change = changes.get(identity(row))
    earlier = (corrections or {}).get(identity(row), ())
    require(row["exact"] and target not in earlier
            and (row["name"] in earlier or change and row["name"] == change["previous"])
            and (not change or change["name"] == target and row.get("sha256") == change["sha256"]),
            f"earlier report changed at {identity(row)}")
    return dict(row, name=target)


def growth(previous, current):
    """Preserve every previous output, distinguishing renames from promotions."""
    changes, corrections = migrations(), corrected()
    units = unit_migrations()
    require(previous and len(current) >= len(previous), "earlier report changed")
    validate_rows(previous)
    additions = current[len(previous):]
    for before, after in zip(previous, current):
        if not before["exact"] and after["exact"]:
            before = promoted(before)
            require(before is not None, "earlier report changed")
            additions.append(after)
        before = regrouped(before, after, before["sha256"], units)
        require(renamed(before, after["name"], changes, corrections) == after, "earlier report changed")
    validate_rows(current)
    counts, sizes = Counter(), Counter()
    for row in additions:
        require(row["exact"], row)
        counts[row["scope"]] += 1
        sizes[row["scope"]] += row["expected"]
    return counts, sizes


def check_digests(lines, current, *, prefix=False):
    hashes = {}
    for line in lines:
        value, key = line.split()
        require(key not in hashes, f"duplicate digest manifest key {key}")
        hashes[key] = value
    for row in current:
        if row["exact"]:
            key = row["scope"] + "/" + row["name"]
            require(key in hashes and hashes.pop(key) == row["sha256"],
                    f"digest manifest differs for {key}")
    require(prefix or not hashes, "unexpected digest manifest entries")


def check_intake(previous, manifest, digests):
    """Reject incompatible input cheaply. Full compiled report comparison still follows."""
    validate_rows(previous)
    require(len(previous) <= len(manifest), "previous report longer than manifest")
    changes, corrections = migrations(), corrected()
    units = unit_migrations()
    expected = []
    for row, spec in zip(previous, manifest):
        if row["status"] == "nonmatch" and spec.get("status") == "match":
            row = promoted(row)
            require(row is not None, "unrecognized fallback promotion")
        row = renamed(row, spec["name"], changes, corrections)
        row = regrouped(row, spec, row["sha256"], units)
        expected.append(row)
        require(all(row.get(k) == value for k, value in spec.items()),
                f"earlier manifest entry changed: {row['scope']}/{row['name']}")
    check_digests(digests, expected, prefix=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("previous", nargs="?", type=Path, help="saved functions-O2.json")
    parser.add_argument("--points", type=int, default=0, help="minimum percentage point gain")
    parser.add_argument("--omega6", action="store_true", help="pin the full c4710c7 baseline")
    parser.add_argument("--preflight", type=Path, metavar="ROM",
                        help="check n64-check input paths and baseline before builds")
    args = parser.parse_args()
    require(args.points >= 0, "negative target")
    if args.preflight:
        require(not args.points, "preflight cannot measure a gain")
        protect_input(args.preflight)
        if args.previous:
            protect_input(args.previous)
            check_intake(baseline(args.previous, args.omega6), records(),
                         Path("config/matches.sha256").read_text().splitlines())
        else:
            require(not args.omega6, "OMEGA6=1 requires PREVIOUS")
        read_rom(args.preflight)
        return
    if not args.previous:
        parser.error("previous report required")
    previous = baseline(args.previous, args.omega6)
    total = sum(r.end - r.start for r in layout()[0] if r.role in ("cpu", "asm"))
    require(total == 811908, "mapped CPU denominator changed")
    # Validate all three images and use the stock mixed image to verify each
    # interval, disjointness, scope and producer totals via the normal report.
    for name in ("asm", "external", "mixed"):
        rom = read_rom(OUT / (name + ".z64"))
    report(rom)
    current = json.loads((OUT / "functions-O2.json").read_text())
    check_digests(Path("config/matches.sha256").read_text().splitlines(), current)
    counts, sizes = growth(previous, current)
    for bank in sorted(counts):
        print(f"{bank:<20} {counts[bank]:4} functions  {sizes[bank]:7,} bytes")
    added = sum(sizes.values())
    print(f"Added {sum(counts.values())} exact functions, {added:,} bytes, "
          f"{100 * added / total:.4f} percentage points")
    require(100 * added >= total * args.points, "growth target missed")


if __name__ == "__main__":
    main()
