"""Measure source changes between trusted checkouts of the same exact functions.

Use the research dependencies. Run at the current checkout root with the
prior checkout as the argument. No game media or target compiler required.
"""
import argparse
from collections import defaultdict
from contextlib import chdir
from pathlib import Path
import re

from source_tree import regrouped, source as unit_source, unit_migrations

from pycparser import c_ast as ast, c_generator, c_parser

from layout import require, rows
from semantics import identity, migrations
from source_audit import parse


def definitions(root):
    """Only definitions owned by the exact manifest. Expand C macros like the ABI audit."""
    units = defaultdict(dict)
    result = {}
    with chdir(root):
        digests = {k: v for v, k in (line.split() for line in
                   Path("config/matches.sha256").read_text().splitlines())}
        for r in rows("config/functions.tsv"):
            if r["status"] == "match":
                group = units[r["unit"]]
                require(r["name"] not in group, "duplicate definition")
                group[r["name"]] = r
        parser, generator = c_parser.CParser(), c_generator.CGenerator()
        for unit, pending in sorted(units.items()):
            for node in parse(unit_source(unit), parser).ext:
                if not isinstance(node, ast.FuncDef) or node.decl.name not in pending:
                    continue
                r = pending.pop(node.decl.name)
                key = identity(r)
                require(key not in result, f"duplicate scoped start {key}")
                result[key] = (r, digests[r["scope"] + "/" + r["name"]], generator.visit(node))
            require(not pending, f"missing C definitions in {unit}: {list(pending)}")
    return result


def compare(before, after, changes):
    """Count each definition once, even across several rounds of edits."""
    units = unit_migrations()
    require(before.keys() == after.keys(), "the set of exact functions changed")
    # Reconcile identifiers, never literals. A declaration or call site
    # that merely follows a renamed function does not earn body credit.
    # Convert only descriptive names back to their old labels. Some
    # resident calls intentionally retain a bank-neutral numeric import.
    names = {r["name"]: r["previous"] for r in changes.values()
             if identity(r) in before and before[identity(r)][0]["name"] == r["previous"]}
    tokens = re.compile(r'''"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|[a-zA-Z_]\w*''')

    def normalize(text):
        return tokens.sub(lambda m: names.get(m[0], m[0]), text)

    result = {}
    for key, (old, expected, original) in before.items():
        current, actual, text = after[key]
        old = regrouped(old, current, expected, units)
        changed = old["name"] != current["name"]
        if changed:
            require(key in changes, f"missing migration {key}")
            r = changes[key]
            require((old["name"], current["name"], actual) ==
                    (r["previous"], r["name"], r["sha256"]), f"unreviewed rename {key}")
        require(dict(old, name=current["name"]) == current and actual == expected,
                f"match changed {key}")
        result[key] = (int(old["end"], 16)-int(old["start"], 16), changed, original != normalize(text))
    return result


def report(results):
    for label, select in (("Renamed", lambda n, b: n),
                          ("Definition changed beyond renames", lambda n, b: b),
                          ("Both", lambda n, b: n and b),
                          ("Union", lambda n, b: n or b)):
        sizes = [size for size, n, b in results.values() if select(n, b)]
        print(f"{label}: {len(sizes):,} functions, {sum(sizes):,} matching bytes")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("prior", type=Path, help="trusted earlier Git worktree")
    parser.add_argument("--list", action="store_true", help="list scoped changed definitions")
    args = parser.parse_args()
    results = compare(definitions(args.prior.resolve()), definitions(Path.cwd()), migrations())
    if args.list:
        for (scope, start), (size, name, body) in sorted(results.items()):
            if name or body:
                print(scope, start, size, "name" if name else "-", "definition" if body else "-", sep="\t")
    report(results)
