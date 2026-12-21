"""Resolve N64 translation units by their stable compiler/profile key."""
from collections import defaultdict
from functools import cache
from pathlib import Path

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


def owner(scopes):
    """Physical placement follows the linker banks, including existing shared units."""
    if len(scopes) > 1:
        return Path("multi_scope")
    scope, = scopes
    if scope == "global":
        return Path("resident")
    require(scope.startswith("overlay_"), f"unexpected N64 scope {scope}")
    return Path("overlays", scope.removeprefix("overlay_"))


def validate(manifest, paths, *, flat=False):
    units = index(paths)
    scopes = defaultdict(set)
    for row in manifest:
        scopes[row["unit"]].add(row["scope"])
    require(units.keys() == scopes.keys(), f"manifest/source mismatch: {units.keys() ^ scopes.keys()}")
    for unit, path in units.items():
        folder = Path("src") if flat else Path("src/n64") / owner(scopes[unit])
        require(path.is_relative_to(folder), f"{path} belongs under {folder}")
    return scopes


if __name__ == "__main__":
    scopes = validate(rows("config/functions.tsv"), Path("src").rglob("*.c"),
                      flat=not Path("src/n64").exists())
    print(f"{len(scopes)} N64 translation units, {sum(len(s) > 1 for s in scopes.values())} multi-scope")
