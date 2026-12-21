"""Resolve N64 translation units by their stable compiler/profile key."""
from collections import defaultdict
from functools import cache
from pathlib import Path
import re

from layout import require, rows


def index(paths):
    result = {}
    for path in paths:
        require(path.stem not in result, f"ambiguous unit {path.stem}: {result.get(path.stem)}, {path}")
        result[path.stem] = path
    return result


@cache
def _units(root):
    # Key by checkout. Semantic comparisons visit two roots in one process.
    return index(sorted((root / "src").rglob("*.c")))


def source(unit, root=Path(".")):
    root = Path(root)
    path = _units(root.resolve()).get(unit)
    require(path is not None, f"missing N64 unit {unit} under {root}")
    return root / path.relative_to(root.resolve())


def has_unit(unit, root=Path(".")):
    # Writers need a fresh view after each promotion.
    return any(p.stem == unit for p in (root / "src").rglob("*.c"))


def destination(unit, scopes, root=Path(".")):
    require(Path(unit).name == unit and unit not in ("", ".", ".."), f"bad unit {unit}")
    if not (root / "src/n64").is_dir():
        return root / "src" / (unit + ".c")  # historical replay and synthetic projects
    folder = owner(scopes)
    if folder == Path("resident"):
        folder /= "unclassified"
    return root / "src/n64" / folder / (unit + ".c")


def create_unit(unit, scopes, text, root=Path(".")):
    """Create a source file and make it visible to subsequent readers."""
    path = destination(unit, scopes, root)
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("x") as out:
        out.write(text)
    _units.cache_clear()


def owner(scopes):
    """Physical placement follows the linker banks, including existing shared units."""
    require(scopes and all(s == "global" or s.startswith("overlay_") and s.isidentifier()
                           for s in scopes), f"unexpected N64 scopes {scopes}")
    if len(scopes) > 1:
        return Path("multi_scope")
    scope, = scopes
    if scope == "global":
        return Path("resident")
    return Path("overlays", scope.removeprefix("overlay_"))


def validate(manifest, paths):
    units = index(paths)
    scopes = defaultdict(set)
    for row in manifest:
        scopes[row["unit"]].add(row["scope"])
    require(units.keys() == scopes.keys(), f"manifest/source mismatch: {units.keys() ^ scopes.keys()}")
    for unit, path in units.items():
        folder = Path("src/n64") / owner(scopes[unit])
        require(path.is_relative_to(folder), f"{path} belongs under {folder}")
    return scopes


def unit_migrations(path=Path("config/unit-migrations.tsv")):
    """Allow only explicit, one-way regroupings of digest-pinned exact functions."""
    result = {}
    for row in rows(path):
        key = row["scope"], row["start"]
        require(key not in result and row["previous"] != row["unit"]
                and all(row[k].isidentifier() for k in ("previous", "unit"))
                and re.fullmatch("[0-9A-F]{8}", row["start"])
                and re.fullmatch("[0-9a-f]{64}", row["sha256"]), f"bad unit migration {key}")
        result[key] = row
    return result


def regrouped(before, after, digest, changes):
    if before.get("unit") == after.get("unit"):
        return before
    key = before["scope"], before["start"]
    change = changes.get(key)
    require(change and before["status"] == "match"
            and (before.get("unit"), after.get("unit"), digest) ==
            (change["previous"], change["unit"], change["sha256"]),
            f"unreviewed unit change {key}")
    return dict(before, unit=after["unit"])


if __name__ == "__main__":
    scopes = validate(rows("config/functions.tsv"), Path("src").rglob("*.c"))
    print(f"{len(scopes)} N64 translation units, {sum(len(s) > 1 for s in scopes.values())} multi-scope")
