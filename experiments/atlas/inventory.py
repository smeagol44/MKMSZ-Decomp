"""Compare Atlas I with a trusted, clean pre-Atlas worktree.

Run from the candidate root with the research dependencies and make setup
in both trees. Each tree runs its own host tools and writes its normal
probe reports under build/. Use dedicated worktrees, without other jobs.
"""
import argparse
from collections import Counter
from contextlib import redirect_stdout
import json
from pathlib import Path
import re
import subprocess
import sys

sys.path.insert(0, str(Path.cwd() / "tools"))
from layout import require  # noqa: E402


def measure():
    """Record the files passed to the actual compilers and analysis passes."""
    import coverage_map
    import external_sdk
    import layout_probe
    import native
    import portability
    import portability_audit
    import workpkg

    inputs = {}

    def observe(module, name, index):
        original = getattr(module, name)

        def record(*args, **kwargs):
            paths = args[index]
            key = name if index == 0 else name + str(args[1])
            inputs[key] = sorted(map(str, paths))
            return original(*args, **kwargs)

        setattr(module, name, record)

    observe(portability, "profile", 2)
    observe(portability_audit, "objects", 2)
    observe(portability_audit, "macros", 0)
    hosts = layout_probe.hosts_for
    compile_host = layout_probe.run_host
    inputs["headers"] = []

    def hosts_for(root):
        units, includes = hosts(root)
        inputs["layout"] = sorted(map(str, units))
        return units, includes

    def run_host(cc, bits, src, text):
        # The probe first tries each header alone before resolving any prefix.
        header = re.fullmatch(r'#include "([^"]+)"\n', text)
        if header and bits == 32:
            inputs["headers"].append(header[1])
        return compile_host(cc, bits, src, text)

    layout_probe.hosts_for = hosts_for
    layout_probe.run_host = run_host
    for module, flags in [(portability, []), (portability_audit, ["--objects"]), (layout_probe, [])]:
        sys.argv = [module.__name__, *flags]
        module.main()

    sdk = {r["start"] for r in external_sdk.catalog()}
    records = native.records()
    return dict(inputs=inputs, manifest=records,
                profiles=[(native.UNIT_FLAGS.get(r["unit"], []), r["unit"] in native.SWAP_UNITS)
                          for r in records],
                groups=[coverage_map.group(r, sdk) for r in records],
                declarations=sorted([*key, *decl] for key, decl in workpkg.declarations().items()))


def inventory(root):
    # Isolate imports, global compiler settings and cwd in the checkout under test.
    data = json.loads(subprocess.check_output(
        [sys.executable, str(Path(__file__).resolve()), "--measure"], cwd=root))
    sources = sorted((root / "src").rglob("*.c"))
    headers = sorted((root / "src").rglob("*.h"))
    units = {p.stem: p for p in sources}
    includes = {p.name: p for p in headers}
    require(len(units) == len(sources) and len(includes) == len(headers), "duplicate basename")
    require(set(units) == {r["unit"] for r in data["manifest"]}, "source/manifest disagreement")
    for key in ("profile32", "profile64", "objects32", "objects64", "layout", "macros", "headers"):
        expected = [str(p.relative_to(root)) for p in sources]
        if key == "macros":
            expected += [str(p.relative_to(root)) for p in headers]
        if key == "headers":
            expected = list(includes)
        actual = data["inputs"][key]
        require(sorted(expected) == sorted(actual), f"{root} {key}: {Counter(expected) - Counter(actual)} missing, "
                f"{Counter(actual) - Counter(expected)} unexpected")
    probe = json.loads((root / "build/layout-probe.json").read_text())
    require(not probe["summary"]["skipped_headers"], "layout skipped headers")

    def normalized(row):
        return dict(row, file=Path(row["file"]).name)

    # Local typedefs can have the same name in different units.
    data["types"] = sorted((name.split("@")[0], row["file"].split("/")[-1], normalized(row))
                           for name, row in probe["types"].items())
    data["assertions"] = sorted(json.dumps(normalized(r), sort_keys=True) for r in probe["assertions"])
    print(f"{len(units)} units, {len(includes)} headers, {len(data['types'])} layouts, "
          f"{len(data['declarations'])} declarations")
    return data, units, includes


def check_paths(before, after):
    """Only allow updates to existing file references inside block comments."""
    original = before.read_bytes()
    edited = after.read_bytes()
    if original == edited:
        return 0

    def previous_path(match):
        path = Path(match[0].decode())
        require(path.is_file(), f"missing reference {path} in {after}")
        if path.parent.name == "task8b":
            return f"docs/task8b/{path.name}".encode()
        return f"{path.parts[0]}/{path.name}".encode()

    def restore(comment):
        return re.sub(rb"\b(?:docs|tests|tools|src)/(?:[\w-]+/)+[\w-]+\.(?:md|py|c|h)\b",
                      previous_path, comment[0])

    require(re.sub(rb"/\*.*?\*/", restore, edited, flags=re.S) == original,
            f"change beyond comment references in {after}")
    return 1


def compare(base):
    from source_tree import regrouped, unit_migrations

    prior, old, headers = inventory(base)
    current, new, includes = inventory(Path.cwd())
    require(headers.keys() == includes.keys(), "header names changed")
    header_refs = sum(check_paths(path, includes[name]) for name, path in headers.items())
    for key in ("profiles", "types", "assertions", "declarations"):
        require(prior[key] == current[key], f"changed {key}")
    digest_path = Path("config/matches.sha256")
    require((base / digest_path).read_bytes() == digest_path.read_bytes(), "digest ledger changed")
    hashes = {name: sha for sha, name in (line.split() for line in digest_path.read_text().splitlines())}
    moves = unit_migrations()
    used, mapping, transfers = set(), {}, Counter()
    for a, b, left, right in zip(prior["manifest"], current["manifest"], prior["groups"],
                                current["groups"], strict=True):
        key = a["scope"], a["start"]
        digest = hashes[a["scope"] + "/" + a["name"]]
        require(regrouped(a, b, digest, moves) == b, f"manifest changed at {key}")
        require(mapping.setdefault(a["unit"], b["unit"]) == b["unit"], f"split unit at {key}")
        if a["unit"] != b["unit"]:
            used.add(key)
        else:
            require(left == right, f"unexpected subsystem change at {key}")
        if left != right:
            transfers[left, right] += 1
    require(used == moves.keys() and set(mapping.values()) == new.keys(), "incomplete migration")
    refs = sum(check_paths(old[unit], new[unit]) for unit in old.keys() & new.keys())
    print(f"Only comment references changed in {refs} retained C files and {header_refs} headers")
    print(f"{len(used)} migrated rows, {len(new.keys() - old.keys())} new groups")
    for (left, right), count in sorted(transfers.items()):
        print(f"{left} -> {right}: {count} reporting assignments")


if __name__ == "__main__":
    if sys.argv[1:] == ["--measure"]:
        with redirect_stdout(sys.stderr):
            result = measure()
        print(json.dumps(result))
    else:
        parser = argparse.ArgumentParser(description=__doc__)
        parser.add_argument("base", type=Path)
        compare(parser.parse_args().base.resolve())
