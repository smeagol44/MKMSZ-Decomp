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

from semantics import RENAMES, address_name, migrations
from layout import BASE


def audit_label_vectors(text):
    """Project only a static GNU label array and its indexed indirect goto.

    pycparser has no address-of-label or computed-goto syntax. Retain
    declarations, label names, vector length, index expression and line
    coordinates for the source audit. This projection is never compiled.
    Actual relocations and destinations are checked by label_vectors.
    """
    arrays = set()

    def labels(match):
        arrays.add(match["name"])
        return match[0].replace("&&", "& ")

    text = re.sub(r"\bstatic\s+void\s*\*\s*(?P<name>\w+)\s*\[\s*\]\s*=\s*"
                  r"\{\s*&&\w+\s*(?:,\s*&&\w+\s*)*,?\s*\}", labels, text)
    for name in sorted(arrays):
        text = re.sub(rf"\bgoto[ \t]+\*[ \t]*(?={re.escape(name)}\s*\[)", "(void)", text)
    return text


def parse(path, parser):
    # Retain cpp source coordinates. Empty GNU constraints are audited separately.
    text = subprocess.check_output(
        ["cpp", "-undef", "-nostdinc", "-Isrc/n64/include", "-Isrc", "-D__inline__=inline",
         "-D__asm__(...)=", path], text=True)
    text = re.sub(r"__asm__\s+__volatile__\s*\([^;]*\)", "", text)
    return parser.parse(audit_label_vectors(text), filename=str(path))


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


def object_shape(t, aliases):
    """Keep element width and signedness across array/typedef layers."""
    if isinstance(t, ast.ArrayDecl):
        return "array(" + object_shape(t.type, aliases) + ")"
    if isinstance(t, ast.TypeDecl):
        return object_shape(t.type, aliases)
    if isinstance(t, ast.IdentifierType) and len(t.names) == 1 and t.names[0] in aliases:
        return object_shape(aliases[t.names[0]], aliases)
    return shape(t, aliases)


def link_labels(path):
    """Read the repository's absolute assignments, failing closed on new syntax."""
    labels = {}
    script = re.sub(r"/\*.*?\*/", "", path.read_text(), flags=re.S)
    for line in script.splitlines():
        if not line.strip():
            continue
        match = re.fullmatch(r"\s*(\w+)\s*=\s*0x([a-fA-F0-9]{8})\s*;\s*", line)
        if not match:
            raise ValueError(f"{path}: unsupported linker statement {line!r}")
        name, address = match[1], int(match[2], 16)
        if labels.setdefault(name, address) != address:
            raise ValueError(f"{path}: conflicting labels for {name}")
    return labels


def object_key(name, scopes, labels):
    """A mixed unit must resolve in every scope to exactly one storage key."""
    keys = set()
    for scope in scopes:
        address = labels[scope].get(name, labels["global"].get(name))
        if address is None:
            return None
        # A resident unit can reference an overlay's address too. Do not
        # infer a particular loaded stage from the spelling of its label.
        owner = "global" if address < BASE else scope
        keys.add(f"{owner}/{address:08X}")
    return next(iter(keys)) if len(keys) == 1 else None


def disagreements(groups):
    return {key: {kind: sorted(locs) for kind, locs in sorted(group.items())}
            for key, group in sorted(groups.items()) if len(group) > 1}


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


def audit(files, manifest, config=Path("config")):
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
    labels = {"global": link_labels(config / "symbols.ld")}
    for scope in set(owners.values()) - {"global"}:
        script = config / (scope + ".ld")
        labels[scope] = link_labels(script) if script.exists() else {}
    storage = defaultdict(lambda: defaultdict(set))
    unresolved = defaultdict(set)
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
                    kind = object_shape(d.type, aliases)
                    if kind == "function":  # A typedef can hide a function declaration.
                        continue
                    address = object_key(d.name, scopes[path.stem], labels)
                    if address is None:
                        unresolved[d.name].add(str(d.coord))
                    else:
                        storage[address][kind].add(f"{d.name} @ {d.coord}")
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
    names_by_scope = {(r["scope"], r["name"]) for r in manifest if address_name(r["name"])}
    files_by_type = {folder: dict(sorted(Counter(p.suffix for p in Path(folder).rglob("*")
                                                if p.is_file() and "__pycache__" not in p.parts).items()))
                     for folder in ("src", "asm", "tests", "tools", "ps1", "docs", "config", "experiments")}
    return {
        "files": files_by_type,
        "manifest_functions": len(manifest),
        "address_named": len(names_by_scope),
        "extern_object_names": len(objects),
        "address_named_objects": sum(bool(re.search(r"[0-9A-Fa-f]{8}$", n)) for n in objects),
        "compiler": dict(Counter(r["compiler"] for r in manifest)),
        "units": len(sizes),
        "single_function_units": sum(n == 1 for n in sizes.values()),
        "largest_units": sizes.most_common(10),
        "external_function_groups": len(declarations),
        "signature_review": disagreements(declarations),
        "external_object_groups": len(storage),
        "object_review": disagreements(storage),
        "unresolved_objects": {name: sorted(locs) for name, locs in unresolved.items()},
        "duplicate_bodies": sorted(sorted(v) for v in bodies.values() if len(v) > 1),
        "locations": {k: sorted(v) for k, v in sites.sites.items()},
    }


def new_signatures(old, current, field="signature_review", *, changes=()):
    """Track new disagreements by symbol and shape, ignoring line movement."""
    previous = old[field].copy()
    if field == "signature_review":
        for r in changes:
            key = r["scope"] + "/"
            before, after = key + r["previous"], key + r["name"]
            if before in previous and after in current[field]:
                if after in previous or before in current[field]:
                    raise ValueError(f"ambiguous signature migration {before}")
                previous[after] = previous.pop(before)
    return {name: sorted(set(group) - set(previous.get(name, {})))
            for name, group in current[field].items()
            if set(group) - set(previous.get(name, {}))}


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--against", type=Path, help="fail for new function or object shape disagreements")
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
    print(len(report["object_review"]), "of", report["external_object_groups"],
          "object groups for review,", len(report["unresolved_objects"]), "unresolved names")
    print({k: len(v) for k, v in report["locations"].items()}, output)
    if previous is not None:
        # Older checkouts have no migrations. Compare all spellings literally there.
        renames = migrations().values() if RENAMES.is_file() else ()
        changes = new_signatures(previous, report, changes=renames)
        if "object_review" not in previous:
            print("Earlier report has no object baseline. Comparing function signatures only.")
        else:
            changes.update(new_signatures(previous, report, "object_review"))
        if changes:
            raise SystemExit("review new signature disagreements: " + json.dumps(changes))
