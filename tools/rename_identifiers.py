"""Give globals and record fields descriptive names, here or in another branch.

config/semantic-identifiers.tsv lists every numeric spelling that received a
name, with the column kind:

  global  previous is an address. All spellings of that address that end in
          the eight digits (field_, D_, or a stage prefix) take the name.
          scope limits an address inside the overlay window to one stage.
  field   previous is a member such as field684, owner its record. Only
          members whose numeric spelling belongs to one record can be ported
          mechanically. The others are reported.

Function names come from the manifest history: config/semantic-renames.tsv
and config/semantic-corrections.tsv.

    python3 tools/rename_identifiers.py --globals [--apply]
    python3 tools/rename_identifiers.py --port PATH... [--apply]
    python3 tools/rename_identifiers.py --uses TABLE.tsv

--globals rewrites src/ and the linker scripts of this tree. One name per
address and file: a second spelling that a file declares with its own type
keeps its number, because the compiled code can depend on that view. --port
rewrites any other file, such as the tools or C files of an unmerged branch.
--uses writes the functions that assign and the functions that only use each
named global, as the C text shows it. A write through a pointer is a use.
"""
import argparse
import csv
import re
from collections import defaultdict
from functools import lru_cache
from pathlib import Path

from layout import require

TABLE = Path("config/semantic-identifiers.tsv")
FIELDS = "kind scope owner previous name evidence".split()
WINDOW = "802ECE30"
SPELLING = re.compile(r"\b([A-Za-z]\w*_)([0-9A-F]{8})\b(?!\.[ch]\b|\.md\b)")
COMMENT = re.compile(r"/\*.*?\*/|//[^\n]*|\"(?:\\.|[^\"\\\n])*\"", re.S)


def table(path=TABLE):
    with path.open(encoding="utf-8", newline="") as f:
        reader = csv.DictReader(f, delimiter="\t")
        require(reader.fieldnames == FIELDS, f"unexpected columns in {path}")
        result = list(reader)
    seen = set()
    for r in result:
        key = r["kind"], r["scope"], r["owner"], r["previous"]
        require(r["kind"] in ("global", "field") and key not in seen and r["evidence"]
                and re.fullmatch(r"[A-Za-z_]\w*", r["name"]), f"bad identifier row {key}")
        if r["kind"] == "global":
            require(re.fullmatch(r"80[0-9A-F]{6}", r["previous"])
                    and (r["scope"] == "global") == (r["previous"] < WINDOW), f"bad scope {key}")
        seen.add(key)
    return result


# (file, address) pairs whose spelling means another object. The actor table is
# indexed by enemy class, which starts at 2, so its base lies on the draw cursor.
OTHER_OBJECTS = {("character_spawn.c", "802C1BB8")}


def scope_of(path):
    parts = Path(path).parts
    if "overlays" in parts:
        return "overlay_" + parts[parts.index("overlays") + 1]
    match = re.fullmatch(r"(overlay_\w+)\.ld", Path(path).name)
    return match[1] if match else "global"


def global_names(rows):
    return {(r["scope"], r["previous"]): r["name"] for r in rows if r["kind"] == "global"}


def spellings(text, scope, names, functions=()):
    """Numeric spellings in code, grouped by the name their address has."""
    found = defaultdict(lambda: defaultdict(int))
    for match in SPELLING.finditer(COMMENT.sub(" ", text)):
        prefix, address = match.groups()
        name = names.get(("global" if address < WINDOW else scope, address))
        if name and not prefix.endswith("func_") and "target_" not in prefix and match[0] not in functions:
            found[name][match[0]] += 1
    return found


def choose(text, scope, names):
    """Which spelling of each address may take the name in this file."""
    result, kept = {}, []
    for name, counts in spellings(text, scope, names).items():
        if re.search(rf"\b{name}\b", COMMENT.sub(" ", text)):
            kept += counts
            continue
        first = max(counts, key=lambda x: (counts[x], x.startswith("field_"), x))
        result[first] = name
        kept += [x for x in counts if x != first]
    return result, kept


def substitute(text, mapping, code=True):
    """Replace whole words, except in the name of a file."""
    if not mapping:
        return text
    words = "|".join(map(re.escape, sorted(mapping, key=len, reverse=True)))
    # In C a member can be called h, so only an include line names a file there.
    pattern = re.compile(rf"(?m)^[ \t]*#[ \t]*include\b.*|\b(?:{words})\b" if code else rf"\b(?:{words})\b(?!\.[ch]\b)")
    return pattern.sub(lambda m: mapping.get(m[0], m[0]), text)


def own_view(text, spelling, name, headers):
    """Does the file declare the spelling itself while an included header has the name?"""
    return bool(re.search(rf"\bextern\b[^;]*\b{spelling}\b", text)) and included(text, headers, name)


def second_views(text, scope, names, headers):
    """The spellings to rename in a file of another branch, and those to keep.

    As in this tree, one spelling of an address takes the name. A spelling that
    the file declares itself stays when an included header already has the name.
    """
    mapping, kept = choose(text, scope, names)
    for spelling, name in list(mapping.items()):
        if own_view(text, spelling, name, headers):
            del mapping[spelling]
            kept.append(spelling)
    return mapping, kept


def apply_globals(names, write):
    paths = [p for p in sorted(Path("src").rglob("*.[ch]"))]
    texts = {p: p.read_text() for p in paths}
    before = dict(texts)
    headers = "\n".join(t for p, t in texts.items() if p.suffix == ".h")
    changed, kept = 0, defaultdict(set)
    # A header and the files that include it have to agree on one spelling.
    shared = choose(headers, "global", names)[0]
    for path, text in texts.items():
        scope = scope_of(path)
        own = {k: v for k, v in names.items() if (path.name, k[1]) not in OTHER_OBJECTS}
        mapping, left = choose(text, scope, own)
        for name, spelling in {n: s for s, n in shared.items()}.items():
            mine = {s for s, n in mapping.items() if n == name}
            if path.suffix == ".h" or not mine or mine == {spelling}:
                continue
            for s in mine:
                if spelling in text or included(text, before, spelling):
                    mapping.pop(s)
                    left.append(s)
        new = substitute(text, mapping)
        for s in left:
            kept[s].add(str(path))
        if new != text:
            texts[path] = new
            changed += 1
            if write:
                path.write_text(new)
    used = set(re.findall(r"\b\w+_[0-9A-F]{8}\b", "\n".join(COMMENT.sub(" ", t) for t in texts.values())))
    for path in [Path("config/symbols.ld"), *sorted(Path("config").glob("overlay_*.ld"))]:
        scope, lines, present = scope_of(path), [], set(re.findall(r"(?m)^(\w+)\s*=", path.read_text()))
        for line in path.read_text().splitlines():
            match = re.match(r"(\w+_([0-9A-F]{8})) = 0x([0-9A-Fa-f]{8});$", line)
            name = match and names.get(("global" if match[2] < WINDOW else scope, match[2]))
            if name and match[2] == match[3].upper() and not match[1].startswith("func_"):
                if name not in present:
                    lines.append(f"{name} = 0x{match[2]};")
                    present.add(name)
                if match[1] not in used:
                    continue
            lines.append(line)
        if write:
            path.write_text("\n".join(lines) + "\n")
    print(f"{changed} source files, {len(kept)} second views keep their number")
    for s, where in sorted(kept.items()):
        print(f"  {s}: {' '.join(sorted(where))}")


def included(text, sources, spelling):
    """Does a header that this text includes, directly or not, use the spelling?"""
    pending, seen = [text], set()
    while pending:
        for name in re.findall(r'#include "([^"]+)"', pending.pop()):
            for path, source in sources.items():
                if path.suffix == ".h" and path.name == Path(name).name and path not in seen:
                    seen.add(path)
                    if spelling in source and re.search(rf"\b{spelling}\b", source):
                        return True
                    pending.append(source)
    return False


@lru_cache
def bare_labels():
    """func_ labels by which older C reached a resident or SDK routine that has a name."""
    with open("config/functions.tsv", encoding="utf-8") as f:
        named = {r["start"]: r["name"] for r in csv.DictReader(f, delimiter="\t") if r["scope"] == "global"}
    with open("config/sdk.tsv", encoding="utf-8") as f:
        named.update({r["start"]: r["name"] for r in csv.DictReader(f, delimiter="\t")})
    return {"func_" + start: name for start, name in named.items() if not name.endswith(start)}


@lru_cache
def function_names(scope):
    """Every earlier spelling of a function that has another name today.

    Several stages have a function at the same address, so a bare label such
    as func_802ECE30 only counts in the files of its own stage.
    """
    with open("config/functions.tsv", encoding="utf-8") as f:
        current = {(r["scope"], r["start"]): r["name"] for r in csv.DictReader(f, delimiter="\t")}
    result, ambiguous = {}, set()
    for path in ("config/semantic-renames.tsv", "config/semantic-corrections.tsv"):
        with open(path, encoding="utf-8") as f:
            for r in csv.DictReader(f, delimiter="\t"):
                name = current.get((r["scope"], r["start"]))
                bare = r["start"] >= WINDOW and r["previous"].startswith("func_")
                if name and name != r["previous"] and (not bare or r["scope"] == scope):
                    if result.setdefault(r["previous"], name) != name:
                        ambiguous.add(r["previous"])
    return {k: v for k, v in result.items() if k not in ambiguous}, ambiguous


def port(paths, rows, write):
    names = global_names(rows)
    headers = {p: p.read_text() for p in Path("src").rglob("*.h")}
    owners = defaultdict(set)
    for r in rows:
        if r["kind"] == "field":
            owners[r["previous"]].add(r["name"])
    # A spelling that another record still uses cannot be told apart by text.
    source = {w for p in Path("src").rglob("*.[ch]") for w in re.findall(r"\bfield[0-9A-F]+\b", p.read_text())}
    fields = {k: next(iter(v)) for k, v in owners.items() if len(v) == 1 and k not in source}
    unclear = set(owners) - set(fields)
    files = [q for p in map(Path, paths) for q in (sorted(p.rglob("*")) if p.is_dir() else [p])
             if q.is_file() and q.suffix in (".c", ".h", ".py", ".inc", ".md", ".tsv", ".txt")]
    for path in files:
        text = path.read_text(errors="surrogateescape")
        scope = scope_of(path)
        functions, ambiguous = function_names(scope)
        mapping = dict(functions)
        mapping.update(fields)
        code, kept = path.suffix in (".c", ".h", ".inc"), []
        if code:
            own = {k: v for k, v in names.items() if (path.name, k[1]) not in OTHER_OBJECTS}
            views, kept = second_views(text, scope, own, headers)
            mapping.update(views)
            # A file that defines such a label itself, as the native host does, means its own routine.
            mapping.update({k: v for k, v in bare_labels().items() if k in text and k not in mapping
                            and not re.search(rf"(?m)^(?:static\b.*|#[ \t]*define[ \t]+){k}\b", text)
                            and not own_view(text, k, v, headers)})
        for match in () if code else SPELLING.finditer(text):
            address = match[2]
            name = names.get(("global" if address < WINDOW else scope, address))
            if name and not match[1].endswith("func_") and "target_" not in match[1]:
                mapping[match[0]] = name
        new = substitute(text, mapping, code)
        left = sorted(set(re.findall(r"\b\w+\b", new)) & (unclear | ambiguous | set(kept)))
        if new != text or left:
            print(path, "changed" if new != text else "", ("check: " + " ".join(left)) if left else "")
        if write and new != text:
            path.write_text(new, errors="surrogateescape")


def write_uses(rows, output):
    with open("config/functions.tsv", encoding="utf-8") as f:
        functions = {r["name"] for r in csv.DictReader(f, delimiter="\t")}
    found = {r["name"]: (set(), set()) for r in rows if r["kind"] == "global"}
    word = re.compile(r"\b\w+\b")
    # An assignment follows the name directly or after its members and indexes.
    target = re.compile(r"(?:\s*(?:\.|->)\s*\w+|\s*\[[^][]*(?:\[[^][]*\][^][]*)*\])*"
                        r"\s*(?:(?:[-+*/%&|^]|<<|>>)?=(?!=)|\+\+|--)")
    for path in sorted(Path("src").rglob("*.c")):
        text = re.sub(r'"(?:\\.|[^"\\])*"', '""', COMMENT.sub(" ", path.read_text()))
        starts = [(m.start(), m[1]) for m in re.finditer(r"(?m)^[A-Za-z_][^;{}#=]*?\b(\w+)\s*\([^;{}]*\)[^;{}()]*\{", text)
                  if m[1] in functions]
        for i, (start, function) in enumerate(starts):
            body = text[start:starts[i + 1][0] if i + 1 < len(starts) else len(text)]
            for m in word.finditer(body):
                if m[0] in found:
                    before = body[:m.start()].rstrip()
                    found[m[0]][0 if target.match(body, m.end()) or before.endswith(("++", "--")) else 1].add(function)
    with open(output, "w", encoding="utf-8") as f:
        f.write("scope\taddress\tname\tassigned_in\tused_in\n")
        for r in rows:
            if r["kind"] == "global":
                writes, uses = found[r["name"]]
                f.write("\t".join((r["scope"], r["previous"], r["name"], " ".join(sorted(writes)) or "-",
                                   " ".join(sorted(uses - writes)) or "-")) + "\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--globals", action="store_true")
    parser.add_argument("--port", nargs="+", metavar="PATH")
    parser.add_argument("--uses", metavar="TABLE")
    parser.add_argument("--apply", action="store_true")
    args = parser.parse_args()
    rows = table()
    if args.globals:
        apply_globals(global_names(rows), args.apply)
    if args.port:
        port(args.port, rows, args.apply)
    if args.uses:
        write_uses(rows, args.uses)
    if not (args.globals or args.port or args.uses):
        kinds = defaultdict(int)
        for r in rows:
            kinds[r["kind"]] += 1
        print(dict(kinds))


if __name__ == "__main__":
    main()
