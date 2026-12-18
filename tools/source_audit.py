"""Review N64 C source by scope. No game media, compiler output or coverage edits."""

import argparse
import csv
from collections import Counter, defaultdict
from hashlib import sha256
import json
from pathlib import Path
import re
import subprocess

from pycparser import c_ast as ast, c_generator, c_parser


def parse(path, parser):
    # Retain cpp source coordinates. Empty GNU constraints are audited separately.
    text = subprocess.check_output(
        ["cpp", "-undef", "-nostdinc", "-Isrc", "-D__inline__=inline",
         "-D__asm__(...)=", path], text=True)
    text = re.sub(r"__asm__\s+__volatile__\s*\([^;]*\)", "", text)
    return parser.parse(text, filename=str(path))


def shape(t, aliases, parameter=False):
    """Coarse source shapes, not proof of ABI compatibility."""
    if isinstance(t, ast.PtrDecl):
        return "ptr"
    if isinstance(t, ast.ArrayDecl):
        return "ptr" if parameter else "array"
    if isinstance(t, ast.FuncDecl):
        return "ptr" if parameter else "function"
    if isinstance(t, ast.TypeDecl):
        return shape(t.type, aliases, parameter)
    if isinstance(t, ast.IdentifierType):
        words = t.names
        if len(words) == 1 and words[0] in aliases:
            return shape(aliases[words[0]], aliases, parameter)
        for word in ("void", "float", "double", "_Bool"):
            if word in words:
                return word
        width = 8 if "char" in words else 16 if "short" in words else 64 if words.count("long") == 2 else 32
        if "char" in words and len(words) == 1:
            return "char"
        return ("u" if "unsigned" in words else "s") + str(width)
    if isinstance(t, ast.Enum):
        return "enum"
    return "aggregate"


def signature(t, aliases):
    result = shape(t.type, aliases)
    if t.args is None:
        return result + "(?)"
    args = ["..." if isinstance(p, ast.EllipsisParam) else shape(p.type, aliases, True)
            for p in t.args.params]
    return result + "(" + ",".join(args) + ")"


class Sites(ast.NodeVisitor):
    """Count distinct source coordinates, including headers once."""

    def __init__(self):
        self.sites = defaultdict(set)

    def add(self, kind, node):
        self.sites[kind].add(str(node.coord))

    def visit_Decl(self, node):
        if node.bitsize is not None:
            self.add("bitfield", node)
        self.generic_visit(node)

    def visit_Constant(self, node):
        if re.fullmatch(r"0[xX][89aAbB][0-9a-fA-F]{7}[uUlL]*", node.value):
            self.add("kseg_literal_candidate", node)

    def shift(self, node, count):
        if node.op in ("<<", ">>", "<<=", ">>=") and not isinstance(count, ast.Constant):
            self.add("nonliteral_shift", node)
        self.generic_visit(node)

    def visit_BinaryOp(self, node):
        self.shift(node, node.right)

    def visit_Assignment(self, node):
        self.shift(node, node.rvalue)


def audit(files, manifest):
    parser = c_parser.CParser()
    generator = c_generator.CGenerator()
    owners = {(r["unit"], r["name"]): r["scope"] for r in manifest}
    scopes = defaultdict(set)
    for (unit, _), scope in owners.items():
        scopes[unit].add(scope)
    if set(scopes) != {f.stem for f in files} or len(owners) != len(manifest):
        raise ValueError("review source/manifest membership or duplicate unit and function")
    definitions = set()
    resident_names = {name for (_, name), scope in owners.items() if scope == "global"}
    declarations = defaultdict(lambda: defaultdict(set))
    objects = set()
    bodies = defaultdict(list)
    sites = Sites()
    sizes = Counter()
    for path in sorted(files):
        tree = parse(path, parser)
        sites.visit(tree)
        aliases = {}
        for item in tree.ext:
            if isinstance(item, ast.Typedef):
                aliases[item.name] = item.type
                continue
            is_body = isinstance(item, ast.FuncDef)
            d = item.decl if is_body else item
            if not isinstance(d, ast.Decl):
                continue
            if not isinstance(d.type, ast.FuncDecl):
                if d.name and "extern" in d.storage:
                    objects.add(d.name)
                continue
            key = path.stem, d.name
            if is_body and key in owners:
                definitions.add(key)
                text = generator.visit(item.body)
                if len(text) >= 128:
                    bodies[sha256(text.encode()).hexdigest()].append(
                        owners[key] + "/" + d.name)
                sizes[path.stem] += 1
            if "static" in d.storage:
                continue
            # Never pool different stage implementations by VMA. A declared
            # resident function has the same name in every importing scope.
            if (path.stem, d.name) in owners:
                scope = owners[key]
            elif d.name in resident_names:
                scope = "global"
            elif len(scopes[path.stem]) == 1:
                scope = next(iter(scopes[path.stem]))
            else:
                continue
            declarations[scope + "/" + d.name][signature(d.type, aliases)].add(str(d.coord))
    if definitions != set(owners):
        raise ValueError(sorted(set(owners) - definitions))
    conflicts = {name: {sig: sorted(locs) for sig, locs in sorted(group.items())}
                 for name, group in sorted(declarations.items()) if len(group) > 1}
    ids = {r["name"] for r in manifest if re.fullmatch(r"func_[0-9a-fA-F]{8}", r["name"])}
    files_by_type = {folder: dict(sorted(Counter(p.suffix for p in Path(folder).rglob("*")
                                                if p.is_file() and "__pycache__" not in p.parts).items()))
                     for folder in ("src", "asm", "tests", "tools", "ps1", "docs", "config", "experiments")}
    return {
        "files": files_by_type,
        "manifest_functions": len(manifest),
        "address_named": len(ids),
        "extern_object_names": len(objects),
        "address_named_objects": sum(bool(re.search(r"[0-9A-Fa-f]{8}$", n)) for n in objects),
        "compiler": dict(Counter(r["compiler"] for r in manifest)),
        "units": len(sizes),
        "single_function_units": sum(n == 1 for n in sizes.values()),
        "largest_units": sizes.most_common(10),
        "external_function_groups": len(declarations),
        "signature_review": conflicts,
        "duplicate_bodies": sorted(sorted(v) for v in bodies.values() if len(v) > 1),
        "locations": {k: sorted(v) for k, v in sites.sites.items()},
    }


def new_signatures(old, current):
    """Track new disagreements by symbol and shape, ignoring line movement."""
    previous = old["signature_review"]
    return {name: sorted(set(group) - set(previous.get(name, {})))
            for name, group in current["signature_review"].items()
            if set(group) - set(previous.get(name, {}))}


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--against", type=Path, help="fail for new signature differences")
    output = Path("build/source-audit.json")
    args = cli.parse_args()
    with open("config/functions.tsv") as f:
        manifest = list(csv.DictReader(f, delimiter="\t"))
    if args.against and args.against.resolve() == output.resolve():
        cli.error("copy the earlier report outside the build directory first")
    previous = json.loads(args.against.read_text()) if args.against else None
    report = audit(list(Path("src").rglob("*.c")), manifest)
    output.parent.mkdir(exist_ok=True, parents=True)
    output.write_text(json.dumps(report, sort_keys=True, indent=2) + "\n")
    print(report["manifest_functions"], "functions in", report["units"], "translation units")
    print(len(report["signature_review"]), "signature groups for review")
    print({k: len(v) for k, v in report["locations"].items()}, output)
    if previous is not None:
        changes = new_signatures(previous, report)
        if changes:
            raise SystemExit("review new signature disagreements: " + json.dumps(changes))
