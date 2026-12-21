"""Attribute host portability diagnostics to root causes. Media-free.

The host probe (tools/portability.py) counts diagnostics by GCC option and
rejected translation units. Those counts mix independent causes with
cascades: one layout assertion in a shared header rejects every unit that
includes it. This audit classifies each deduplicated diagnostic site, ties
it to the macro or assertion that produced it, attributes rejected units to
their error roots and scans the source for explicit target dependencies.

Categories describe what blocks host compilation or what a host build would
have to model. They are not defects, and their counts must not be combined
into a portability percentage. See docs/campaigns/delta/delta4.md.
"""

import argparse
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor
import csv
import json
import os
from pathlib import Path
import re
import subprocess

SCHEMA = 1

STRICT = {
    "-Wimplicit-function-declaration": "implicit-declaration",
    "-Wint-conversion": "int-conversion",
    "-Wincompatible-pointer-types": "incompatible-pointer",
    "-Wimplicit-int": "implicit-int",
    "-Wreturn-mismatch": "return-mismatch",
    "-Wdeclaration-missing-parameter-type": "missing-parameter-type",
}
PROTOTYPE = {"-Wstrict-prototypes": "old-style-declaration", "-Wcast-function-type": "function-cast"}
ASSERT = re.compile(r"size of array '(?P<name>check_\w+)' is negative")
DEFINE = re.compile(r"^[ \t]*#[ \t]*define[ \t]+(?P<name>[A-Za-z_]\w*)(?P<params>\([^)]*\))?(?P<body>.*)$")
IDENT = re.compile(r"[A-Za-z_]\w*")
KEYWORDS = {"if", "for", "while", "switch", "return", "sizeof", "do", "else", "case", "goto"}

# Explicit target dependencies found by a lexical scan of comment-free source.
# These are presence counts. A site can need host modeling without a diagnostic.
DEPENDENCIES = {
    "inline-asm": re.compile(r"\b(?:__asm__|asm)\b\s*(?:__volatile__|volatile)?\s*\("),
    "register-binding": re.compile(r"\bregister\b[^;{}()]*\b(?:__asm__|asm)\s*\("),
    "label-address": re.compile(r"(?:^|[=,{(]\s*)&&\s*[A-Za-z_]\w*"),
    "computed-goto": re.compile(r"\bgoto\s*\*"),
    "kseg0-literal": re.compile(r"\b0[xX][89][0-9A-Fa-f]{7}[uUlL]*\b"),
    "kseg1-literal": re.compile(r"\b0[xX][abAB][0-9A-Fa-f]{7}[uUlL]*\b"),
    "libultra-call": re.compile(r"\b(?:os|__os)[A-Z]\w*\s*\("),
    "target-access-macro": re.compile(r"\bTARGET_(?:DELAY_SLOT_)?AT\s*\("),
    "volatile": re.compile(r"\bvolatile\b"),
    "gnu-attribute": re.compile(r"\b__attribute__\b"),
}


def blank(text):
    """Replace comments, string and character literals with spaces. Keep lines and columns."""
    out, i, n = [], 0, len(text)
    while i < n:
        c = text[i]
        if text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            out.append(re.sub(r"[^\n]", " ", text[i:j]))
            i = j
        elif text.startswith("//", i):
            j = text.find("\n", i)
            j = n if j < 0 else j
            out.append(" " * (j - i))
            i = j
        elif c in "\"'":
            j = i + 1
            while j < n and text[j] != c and text[j] != "\n":
                j += 2 if text[j] == "\\" else 1
            j = min(j + 1, n)
            out.append(c + re.sub(r"[^\n]", " ", text[i + 1:j - 1]) + (c if j - 1 > i else ""))
            i = j
        else:
            out.append(c)
            i += 1
    return "".join(out)


def macros(paths):
    """Project macro definitions: name -> (file, line, function-like, body identifiers)."""
    table = {}
    for path in paths:
        lines = blank(Path(path).read_text(errors="replace")).split("\n")
        k = 0
        while k < len(lines):
            start = k
            line = lines[k]
            while line.endswith("\\") and k + 1 < len(lines):
                k += 1
                line = line[:-1] + " " + lines[k]
            m = DEFINE.match(line)
            if m:
                table[m["name"]] = (str(path), start + 1, m["params"] is not None,
                                    set(IDENT.findall(m["body"])))
            k += 1
    return table


def written_macro(text_line, column, table):
    """The project macro whose invocation is written at the caret, if any."""
    if column is None:
        return None
    m = IDENT.match(text_line, max(column - 1, 0))
    if m and m[0] in table:
        return m[0]
    # The caret can sit on an argument. Take the innermost enclosing invocation.
    depth, i = 0, column - 2
    while i >= 0:
        c = text_line[i]
        if c == ")":
            depth += 1
        elif c == "(":
            if depth == 0:
                k = i
                while k > 0 and text_line[k - 1] in " \t":
                    k -= 1
                word = re.search(r"([A-Za-z_]\w*)$", text_line[:k])
                if word and word[1] in table and table[word[1]][2]:
                    return word[1]
            else:
                depth -= 1
        i -= 1
    return None


def functions(text):
    """Top-level brace blocks named by the identifier before their parameter list.

    A lexical heuristic for attribution only. It ignores aggregate initializers
    and struct bodies. Returns (name, first line, last line), 1-based.
    """
    clean = blank(text)
    clean = re.sub(r"^[ \t]*#(?:\\\n|[^\n])*", lambda m: re.sub(r"[^\n]", " ", m[0]), clean, flags=re.M)
    result, depth, start, name = [], 0, None, None
    line = 1
    for i, c in enumerate(clean):
        if c == "\n":
            line += 1
        elif c == "{":
            if depth == 0:
                head = clean[max(0, i - 400):i]
                m = re.search(r"([A-Za-z_]\w*)\s*\((?:[^()]|\([^()]*\))*\)\s*$", head)
                name = m[1] if m and m[1] not in KEYWORDS and not re.search(r"=\s*$", head) else None
                start = line
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0 and name:
                result.append((name, start, line))
                name = None
    return result


def enclosing(spans, line):
    for name, first, last in spans:
        if first <= line <= last:
            return name
    return None


def operand(line, column):
    """Text after the cast whose opening parenthesis is at the caret, and the text before it."""
    i = max((column or 1) - 1, 0)
    if i >= len(line) or line[i] != "(":
        return None, line[:i]
    depth = 0
    for j in range(i, len(line)):
        depth += {"(": 1, ")": -1}.get(line[j], 0)
        if depth == 0:
            return line[j + 1:].lstrip(), line[:i]
    return None, line[:i]


def operand_root(sub, line, column, table=()):
    """Group a direct pointer-width cast by what the integer or pointer is."""
    rest, before = operand(line, column)
    if rest is None:
        return "expression:unparsed"
    lit = re.match(r"\(?\s*(0[xX][0-9A-Fa-f]+)", rest)
    if lit:
        return "literal:" + address_kind(lit[1])
    if sub == "pointer-to-int":
        if re.search(r"\bargs\s*\[[^]]*\]\s*=\s*$", before):
            return "store:argument-word"
        if rest.startswith("&"):
            return "operand:object-address"
        if re.match(r"func_[0-9A-Fa-f]{8}\b(?!\s*\()", rest):
            return "operand:function-address"
        return "operand:pointer-value"
    call = re.match(r"([A-Za-z_]\w*)\s*\(", rest)
    if call:
        return ("macro:" if call[1] in table else "call:") + call[1]
    if rest.startswith("*") or re.match(r"[\w.]*(?:->|\.|\[)", rest):
        word = re.match(r"\*?\s*[\w]+(?:(?:->|\.)(\w+)|\s*\[)", rest)
        field = word[1] if word and word[1] else "element"
        return "stored-word:" + field
    if rest.startswith("("):
        return "operand:address-arithmetic"
    return "operand:integer-variable"


def address_kind(value):
    v = int(value, 16)
    if 0x80000000 <= v < 0xA0000000:
        return "kseg0"
    if 0xA0000000 <= v < 0xC0000000:
        return "kseg1"
    return "small" if v < 0x10000 else "other"


def classify(event, text, table):
    """(category, subcategory, root) for one diagnostic site."""
    option, message = event["option"], event["message"]
    line = text[event["line"] - 1] if 0 < event["line"] <= len(text) else ""
    column = event.get("column")
    m = ASSERT.search(message)
    if m or "static assertion failed" in message:
        name = m["name"] if m else f"line {event['line']}"
        return "layout-assertion", "pointer-width" if event["bits"] == 64 else "other", \
            f"{event['file']}:{name}"
    if option in STRICT:
        return "c-strictness", STRICT[option], f"{event['file']}:{event['line']}"
    if option in PROTOTYPE or "called through a non-compatible type" in message:
        return "prototype", PROTOTYPE.get(option, "incompatible-call"), f"{event['file']}:{event['line']}"
    macro = written_macro(line, column, table)
    if option in ("-Wint-to-pointer-cast", "-Wpointer-to-int-cast"):
        sub = "int-to-pointer" if option == "-Wint-to-pointer-cast" else "pointer-to-int"
        if macro:
            return "pointer-width", sub, "macro:" + macro
        return "pointer-width", sub, operand_root(sub, line, column, table)
    if option == "-Wcast-align":
        if macro:
            return "alignment", "cast-align", "macro:" + macro
        cast = re.match(r"\(\s*((?:const\s+|volatile\s+)*[A-Za-z_][\w\s]*?)\s*\*+\s*\)",
                        line[max((column or 1) - 1, 0):])
        return "alignment", "cast-align", "cast:" + (" ".join(cast[1].split()) if cast else "unparsed")
    if "comparison between pointer and integer" in message:
        return "pointer-width", "pointer-int-compare", "expression"
    return "other", option, f"{event['file']}:{event['line']}"


def rows(path):
    with open(path, newline="") as f:
        return list(csv.DictReader(f, delimiter="\t"))


def audit(probe, root=Path(".")):
    """Classify a tools/portability.py result. Paths are repository-relative."""
    sources = sorted({*(str(p.relative_to(root)) for p in (root / "src").rglob("*.[ch]"))}
                     | {e["file"] for b in ("32", "64") for e in probe[b]["events"]})
    table = macros([root / s for s in sources if (root / s).is_file()])
    text, spans = {}, {}

    def lines(name):
        if name not in text:
            p = root / name
            raw = p.read_text(errors="replace") if p.is_file() else ""
            text[name] = raw.split("\n")
            spans[name] = functions(raw)
        return text[name]

    manifest = {}
    if (root / "config/functions.tsv").is_file():
        for r in rows(root / "config/functions.tsv"):
            manifest[(r["unit"], r["name"])] = r["status"]

    result = dict(schema=SCHEMA, compiler=probe.get("compiler"), flags=probe.get("flags"),
                  units=probe["32"]["units"], profiles={})
    for bits in ("32", "64"):
        sites = {}
        for e in probe[bits]["events"]:
            key = (e["file"], e["line"], e["column"], e["level"], e["option"])
            site = sites.setdefault(key, dict(e, bits=int(bits), units=set()))
            site["units"].add(e["unit"])
        categories = defaultdict(lambda: dict(sites=0, units=set(), roots=Counter(), functions=set(), exact=set()))
        roots = defaultdict(lambda: dict(sites=0, units=set(), errors=0, functions=set(), exact=set()))
        unit_errors = defaultdict(set)
        for key, site in sorted(sites.items()):
            cat, sub, rootkey = classify(site, lines(site["file"]), table)
            c = categories[f"{cat}/{sub}"]
            c["sites"] += 1
            c["units"] |= site["units"]
            c["roots"][rootkey] += 1
            r = roots[(cat, sub, rootkey)]
            r["sites"] += 1
            r["units"] |= site["units"]
            if site["level"] == "error":
                r["errors"] += 1
                for u in site["units"]:
                    unit_errors[u].add(f"{cat}:{rootkey}")
            if site["file"].endswith(".c"):
                lines(site["file"])
                fn = enclosing(spans[site["file"]], site["line"])
                if fn:
                    unit = Path(site["file"]).stem
                    for group in (r, c):
                        group["functions"].add(f"{unit}/{fn}")
                        if manifest.get((unit, fn)) == "match":
                            group["exact"].add(f"{unit}/{fn}")
        rejected = sorted(unit_errors)
        blockers = Counter(k for u in rejected for k in unit_errors[u])
        sole = Counter(next(iter(unit_errors[u])) for u in rejected if len(unit_errors[u]) == 1)
        # Distinct combinations of error roots. A unit compiles only when every
        # root in its combination is resolved; removing a layout assertion would
        # hide the layout change it detects rather than resolve it.
        combos = Counter(tuple(sorted(unit_errors[u])) for u in rejected)
        result["profiles"][bits] = dict(
            sites=len(sites),
            rejected=len(rejected),
            error_roots=len(blockers),
            categories={k: dict(sites=v["sites"], units=len(v["units"]), roots=len(v["roots"]),
                                functions=len(v["functions"]), exact_functions=len(v["exact"]))
                        for k, v in sorted(categories.items())},
            functions={cat: dict(functions=len(set().union(*(v["functions"] for k, v in categories.items()
                                                             if k.startswith(cat + "/")))),
                                 exact_functions=len(set().union(*(v["exact"] for k, v in categories.items()
                                                                   if k.startswith(cat + "/")))))
                       for cat in sorted({k.split("/")[0] for k in categories})},
            roots=sorted(({"category": k[0], "sub": k[1], "root": k[2], "sites": v["sites"],
                           "units": len(v["units"]), "errors": v["errors"],
                           "functions": len(v["functions"]), "exact_functions": len(v["exact"])}
                          for k, v in roots.items()),
                         key=lambda r: (-r["units"], -r["sites"], r["root"])),
            rejected_by_root={k: n for k, n in blockers.most_common()},
            sole_root={k: n for k, n in sole.most_common()},
            combinations=[dict(roots=list(k), units=n) for k, n in
                          sorted(combos.items(), key=lambda kv: (-kv[1], kv[0]))],
        )
    result["dependencies"], unit_deps = dependencies(root, manifest)
    result["tiers"] = tiers(probe, unit_deps, root)
    return result


def tiers(probe, unit_deps, root):
    """Group units by what stands between them and host compilation.

    no-diagnostic: no host diagnostic at either width and no lexical target
    dependency (volatile excluded). layout-only: as above, except that at
    -m64 every error is a layout assertion. Neither tier means the code is
    portable. It may still read big-endian target data through pointers.
    """
    seen = defaultdict(lambda: defaultdict(set))
    for bits in ("32", "64"):
        for e in probe[bits]["events"]:
            seen[bits][e["unit"]].add("layout" if e["level"] == "error" and ASSERT.search(e["message"])
                                      else e["option"])
    extents = defaultdict(lambda: [0, 0])
    if (root / "config/functions.tsv").is_file():
        for r in rows(root / "config/functions.tsv"):
            if r["status"] == "match":
                extents[r["unit"]][0] += 1
                extents[r["unit"]][1] += int(r["end"], 16) - int(r["start"], 16)
    groups = defaultdict(list)
    for path in sorted((root / "src").rglob("*.c")) if (root / "src").is_dir() else []:
        unit = str(path.relative_to(root))
        blocked = unit_deps.get(unit, set()) - {"volatile", "gnu-attribute"}
        if blocked or seen["32"][unit]:
            tier = "other"
        elif not seen["64"][unit]:
            tier = "no-diagnostic"
        elif seen["64"][unit] == {"layout"}:
            tier = "layout-only"
        else:
            tier = "other"
        groups[tier].append(path.stem)
    return {k: dict(units=len(v), exact_functions=sum(extents[u][0] for u in v),
                    exact_bytes=sum(extents[u][1] for u in v), names=sorted(v) if k != "other" else None)
            for k, v in sorted(groups.items())}


def dependencies(root, manifest):
    """Lexical counts of explicit target dependencies per category."""
    per = {k: dict(sites=0, units=set(), functions=set(), exact=set()) for k in DEPENDENCIES}
    by_unit = defaultdict(set)
    paths = sorted((root / "src").rglob("*.[ch]")) if (root / "src").is_dir() else []
    for path in paths:
        raw = path.read_text(errors="replace")
        clean = blank(raw)
        clean = re.sub(r"^[ \t]*#[ \t]*(?:include|pragma|line|error).*$", "", clean, flags=re.M)
        spans = functions(raw) if path.suffix == ".c" else []
        unit = path.stem
        for kind, rx in DEPENDENCIES.items():
            for m in rx.finditer(clean):
                if kind == "inline-asm" and re.search(r"\bregister\b[^;{}]*$", clean[:m.start()]):
                    continue  # a register binding, counted separately
                line = clean.count("\n", 0, m.start()) + 1
                d = per[kind]
                d["sites"] += 1
                d["units"].add(str(path.relative_to(root)))
                by_unit[str(path.relative_to(root))].add(kind)
                fn = enclosing(spans, line)
                if fn:
                    d["functions"].add(f"{unit}/{fn}")
                    if manifest.get((unit, fn)) == "match":
                        d["exact"].add(f"{unit}/{fn}")
    return {k: dict(sites=v["sites"], files=len(v["units"]), functions=len(v["functions"]),
                    exact_functions=len(v["exact"])) for k, v in per.items()}, by_unit


OBJECT_FLAGS = ["-std=gnu99", "-ffreestanding", "-nostdinc", "-Isrc/n64/include", "-Isrc", "-O0", "-c",
                "-fdiagnostics-format=json", "-o", os.devnull]


def object_error(entry):
    message = entry["message"]
    if ASSERT.search(message):
        return "layout-assertion"
    if "invalid register name" in message:
        return "register-binding"
    if "unknown register name" in message:
        return "asm-clobber"
    option = entry.get("option", "").replace("-Werror=", "-W")
    if option in STRICT:
        return "c-strictness"
    return "other"


def objects(cc, bits, paths, strict, jobs=4):
    """Compile each unit to a discarded host object.

    The syntax probe never generates code, so it cannot see MIPS register
    bindings or asm clobbers. GCC also stops generating code after the first
    error, so a unit rejected for layout can hide these. Report both the
    rejected units and the error categories seen in each.
    """
    def one(path):
        p = subprocess.run([cc, f"-m{bits}", *OBJECT_FLAGS, *strict, str(path)],
                           capture_output=True, text=True, env=dict(os.environ, LC_ALL="C"))
        kinds = set()
        if p.stderr.strip():
            for entry in json.loads(p.stderr):
                if entry["kind"] in ("error", "fatal error"):
                    kinds.add(object_error(entry))
        if bool(p.returncode) != bool(kinds):
            raise RuntimeError(f"unexplained compiler exit {p.returncode}: {path}")
        return str(path), sorted(kinds)
    with ThreadPoolExecutor(jobs) as pool:
        done = dict(pool.map(one, paths))
    rejected = {u: k for u, k in done.items() if k}
    return dict(units=len(paths), rejected=len(rejected),
                categories=dict(Counter(k for kinds in rejected.values() for k in kinds).most_common()),
                only=dict(Counter(kinds[0] for kinds in rejected.values() if len(kinds) == 1).most_common()))


def summary(result):
    lines = [f"Host probe: {result['compiler']} · {result['units']} units"]
    for bits, p in result["profiles"].items():
        lines.append(f"-m{bits}: {p['rejected']} rejected units from {p['error_roots']} error roots; "
                     f"{p['sites']} diagnostic sites")
        for k, n in list(p["rejected_by_root"].items())[:8]:
            lines.append(f"    {n:5d} units  {k}")
        for k, v in p["categories"].items():
            lines.append(f"  {k:40s} {v['sites']:5d} sites {v['units']:5d} units {v['roots']:4d} roots "
                         f"{v['functions']:5d} functions")
        for k, v in p["functions"].items():
            lines.append(f"  {k + ' (any)':40s} {v['functions']:5d} functions, {v['exact_functions']} exact")
    for bits, o in result.get("objects", {}).items():
        lines.append(f"-m{bits} host objects: {o['rejected']} of {o['units']} units rejected; "
                     f"categories {o['categories']}; sole {o['only']}")
    lines.append("Target dependencies (lexical presence, overlapping):")
    for k, v in result["dependencies"].items():
        lines.append(f"  {k:22s} {v['sites']:5d} sites {v['files']:4d} files "
                     f"{v['functions']:5d} functions ({v['exact_functions']} exact)")
    lines.append("Unit tiers (not a portability score):")
    for k, v in result["tiers"].items():
        lines.append(f"  {k:14s} {v['units']:5d} units {v['exact_functions']:5d} exact functions "
                     f"{v['exact_bytes']:7d} exact bytes")
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("probe", nargs="?", default="build/portability.json",
                        help="result of tools/portability.py")
    parser.add_argument("-o", "--output", default="build/portability-audit.json")
    parser.add_argument("--objects", action="store_true",
                        help="also compile every unit to a host object at -m32 and -m64")
    parser.add_argument("--cc", default="gcc")
    parser.add_argument("-j", "--jobs", type=int, default=os.cpu_count() or 1)
    args = parser.parse_args()
    if not Path("src").is_dir():
        parser.error("run at the repository root")
    probe = json.loads(Path(args.probe).read_text())
    result = audit(probe)
    if args.objects:
        import portability
        strict = portability.strict_flags(args.cc)
        paths = sorted(Path("src").rglob("*.c"))
        result["objects"] = {str(b): objects(args.cc, b, paths, strict, args.jobs) for b in (32, 64)}
    out = Path(args.output)
    out.parent.mkdir(exist_ok=True)
    out.write_text(json.dumps(result, indent=1, sort_keys=True) + "\n")
    print(summary(result))
    print(out)


if __name__ == "__main__":
    main()
