"""Measure native readiness of the recovered C at three separate levels. Media-free.

Operation Delta VIII. Every translation unit under src/ is placed on a ladder
at each host pointer width, -m32 (i386) and -m64 (x86-64):

1. compile   the unmodified unit compiles to a host object ("as-is"), or it
             compiles after two mechanical host-build decisions applied to a
             temporary copy ("host profile"): MIPS register bindings removed
             and target layout assertions isolated to the N64 build.
2. link      the host-profile object and every C unit it transitively
             references compile, and every reference resolves to recovered C,
             to target data (supplied by a data image on a host), or to the
             host C runtime. The closed set is then linked for real with GNU
             ld, and declarations are compared across units with GCC LTO.
3. verified  the unit is executed by a fixture in Delta VI, Delta VII or
             Aurora I and compared line by line with an independent oracle.

Hazard flags are measured separately and never folded into a level: pointer
width and alignment diagnostics, use of a record whose host layout differs
from the target's, platform coupling (libultra, fixed target addresses,
target access macros, inline asm) and dependence on target data.

Nothing is executed, no production file is modified and no ROM is read.
Counts are units, exact functions and exact bytes at a level. They are not
a percentage of a port and must not be added into one score. See
docs/campaigns/delta/delta8.md.
"""

import argparse
from collections import Counter, defaultdict, deque
from concurrent.futures import ThreadPoolExecutor
import csv
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

import layout_probe  # noqa: E402
import portability  # noqa: E402
import portability_audit  # noqa: E402

SCHEMA = 1
METHOD = "delta8-v1"
OUT = Path("build/native-readiness.json")
WIDTHS = (32, 64)

# Same warnings as the host probe, but the object is kept so that its symbols can be
# linked. -fcommon reproduces the target compiler's tentative definitions.
# Include paths are added per tree, so a host-profile copy never falls back to production headers.
FLAGS = [f for f in portability.FLAGS if f != "-fsyntax-only" and not f.startswith("-I")] + \
    ["-O0", "-c", "-fcommon", "-fgnu89-inline", "-fno-pic", "-fno-pie"]
# -fgnu89-inline: the target compiler emits an external body for a plain inline
# definition. Under C99 rules draw_nodes.c leaves three inline helpers undefined.
HAZARD_OPTIONS = {
    "-Wpointer-to-int-cast": "pointer-to-int",
    "-Wint-to-pointer-cast": "int-to-pointer",
    "-Wcast-align": "cast-align",
}
# A MIPS register name after a declarator: register int x __asm__("$16"), y __asm__("$17");
REGISTER_BINDING = re.compile(r"(?<=[\w\]])\s*\b(?:__asm__|asm)\s*\(\s*\"\$\w+\"\s*\)")
# An empty-template asm statement is a compiler barrier. Its MIPS clobbers mean nothing on a host.
BARRIER = re.compile(r"\b(?:__asm__|asm)\b(?:\s+(?:__volatile__|volatile))?\s*\(\s*\"\"\s*:[^;]*?\)\s*;")
MIPS_CLOBBER = re.compile(r"\s*,\s*\"\$\w+\"|\"\$\w+\"\s*,?")
# Symbols a hosted C runtime provides. GCC can emit calls to them for aggregate copies.
# sqrtf is correctly rounded under IEEE 754 on both the target (sqrt.s) and a host. Other
# libm routines are not interchangeable with the target's and stay target code.
HOST_RUNTIME = {"memcpy", "memset", "memmove", "memcmp", "abort", "abs", "sqrtf"}


LIBGCC_HELPER = re.compile(r"__(?:u?(?:div|mod)[sdt]i3|u?divmod[dt]i4|(?:ashl|ashr|lshr|mul|neg)[dt]i[23]|"
                           r"u?cmp[dt]i2|fix(?:uns)?[sdtx]f[dt]i|float(?:un)?[dt]i[sdtx]f|(?:popcount|clz|ctz|ffs|parity|bswap)[sdt]i2)")


def libgcc(cc, bits):
    """("libgcc" when it links at this width, else None; helper names). The names follow libgcc's naming, such as __udivdi3 on i386."""
    with tempfile.TemporaryDirectory() as temp:
        src, exe = Path(temp) / "t.c", Path(temp) / "t"
        src.write_text("unsigned long long f(unsigned long long a, unsigned long long b) { return a / b; }\n")
        p = subprocess.run([cc, f"-m{bits}", "-nostdlib", "-static", "-no-pie", "-fno-pie", "-Wl,-e,0",
                            "-Wl,--no-warn-rwx-segments", str(src), "-lgcc", "-o", str(exe)],
                           capture_output=True, text=True)
    return ("libgcc" if p.returncode == 0 else None), LIBGCC_HELPER
PLATFORM = ("libultra-call", "kseg0-literal", "kseg1-literal", "target-access-macro", "inline-asm",
            "computed-goto")

TEXT_START, TEXT_END = 0x80000450, 0x98E70 + 0x7FFFF400   # resident code (ROM 0x1050-0x98E70), half-open


def rows(path):
    with open(path, newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f, delimiter="\t", quoting=csv.QUOTE_NONE))


# ---------------------------------------------------------------------------
# Inventory


def inventory(root):
    """Units under src/, exact functions and bytes per unit stem, and their scopes."""
    paths = sorted((root / "src").rglob("*.c"))
    stems = Counter(p.stem for p in paths)
    if any(n > 1 for n in stems.values()):
        raise SystemExit(f"unit stems must be unique: {[s for s, n in stems.items() if n > 1]}")
    exact = defaultdict(lambda: dict(functions=[], bytes=0, scopes=set(), sizes={}))
    for r in rows(root / "config/functions.tsv"):
        if r["status"] == "match":
            e = exact[r["unit"]]
            size = int(r["end"], 16) - int(r["start"], 16)
            e["functions"].append(r["name"])
            e["bytes"] += size
            e["sizes"][r["name"]] = e["sizes"].get(r["name"], 0) + size
            e["scopes"].add(r["scope"])
    units = {}
    for p in paths:
        rel = p.relative_to(root)
        e = exact.get(p.stem, dict(functions=[], bytes=0, scopes=set(), sizes={}))
        units[str(rel)] = dict(stem=p.stem, subsystem=subsystem(rel), functions=sorted(e["functions"]),
                               bytes=e["bytes"], scopes=sorted(e["scopes"]), sizes=e["sizes"])
    return units


def subsystem(rel):
    """The source_tree.py grouping: resident/<area>, overlays/<stage> or multi_scope."""
    parts = rel.parts
    if len(parts) >= 4 and parts[1] == "n64" and parts[2] in ("resident", "overlays"):
        return f"{parts[2]}/{parts[3]}"
    if len(parts) >= 3 and parts[1] == "n64":
        return parts[2]
    return "/".join(parts[:-1]) or "."


def ranges(root, *names):
    out = []
    for name in names:
        if (root / name).is_file():
            for r in rows(root / name):
                start = int(r["start"], 16)
                out.append((start, start + int(r["size"]), r["name"]))
    return out


def target_symbols(root):
    """Linker-script labels classified by name and address.

    c-alias: a label at the start of an exact C function under another name; resolved to
    that function when its definition is global, else it stays a blocker.
    sdk: a libultra routine of config/sdk*.tsv, by name or by an address inside one
    (func_8008A3D0 is osAiSetFrequency). context: the context switch routines of
    config/context.tsv. Otherwise target code or target data by address.
    """
    sdk_ranges = ranges(root, "config/sdk.tsv", "config/sdk_external.tsv")
    context_ranges = ranges(root, "config/context.tsv")
    sdk = {n for _, _, n in sdk_ranges}
    starts = {(r["scope"], int(r["start"], 16)): r["name"] for r in rows(root / "config/functions.tsv")
              if r["status"] == "match"}
    files = {int(r["id"], 16): int(r["start"], 16) for r in rows(root / "config/files.tsv")}
    text_end = {r["scope"]: layout_probe_base() + int(r["text_end"], 16) - files[int(r["id"], 16)]
                for r in rows(root / "config/overlays.tsv")}
    table = {}
    for script in sorted((root / "config").glob("*.ld")):
        scope = script.stem if script.stem.startswith("overlay_") else "global"
        for m in re.finditer(r"^\s*([A-Za-z_]\w*)\s*=\s*(0[xX][0-9A-Fa-f]+)\s*;", script.read_text(), re.M):
            name, addr = m[1], int(m[2], 16)
            inside = lambda rs: scope == "global" and any(a <= addr < e for a, e, _ in rs)  # noqa: E731
            if (scope, addr) in starts:
                # Another name for the start of recovered C, such as gameplay_sfx_wrapper.
                table[name] = dict(kind="c-alias", address=f"{addr:08X}", scope=scope, target=starts[(scope, addr)])
                continue
            if name in sdk or inside(sdk_ranges):
                kind = "sdk"
            elif inside(context_ranges):
                kind = "context"
            elif scope == "global":
                kind = "target-code" if TEXT_START <= addr < TEXT_END else "target-data"
            else:
                kind = "target-code" if layout_probe_base() <= addr < text_end[scope] else "target-data"
            table[name] = dict(kind=kind, address=f"{addr:08X}", scope=scope)
    for name in sdk:
        table.setdefault(name, dict(kind="sdk", address=None, scope="global"))
    return table


def layout_probe_base():
    import layout
    return layout.BASE


# ---------------------------------------------------------------------------
# Host-profile tree: a temporary copy, never the production files


def host_profile(text):
    """Remove MIPS register bindings and barrier clobbers, neutralize layout assertions.

    Keeps line numbers. Returns the text and the number of bindings and clobbers removed.
    """
    text, n = REGISTER_BINDING.subn("", text)
    count = [0]

    def barrier(m):
        stmt, k = MIPS_CLOBBER.subn("", m[0])
        count[0] += k
        return stmt
    text = BARRIER.sub(barrier, text)
    return layout_probe.neutralize(text), n + count[0]


def mirror(root, dest):
    """Copy src/ to dest/src with the host profile applied to every .c and .h file."""
    removed = {}
    for path in (root / "src").rglob("*"):
        if path.suffix not in (".c", ".h") or not path.is_file():
            continue
        out = dest / path.relative_to(root)
        out.parent.mkdir(parents=True, exist_ok=True)
        text, n = host_profile(path.read_text(errors="replace"))
        out.write_text(text)
        if n:
            removed[str(path.relative_to(root))] = n
    return removed


# ---------------------------------------------------------------------------
# Compilation


def relaxed_flags(cc):
    """Inverse of the GCC 14 C99 errors, as far as this compiler knows them.

    Dropping the explicit -Werror= flags is not enough on GCC 14, where these
    are errors by default. Used only for relaxed objects, which never count.
    """
    flags = []
    for strict in portability.STRICT_C:
        flag = strict.replace("-Werror=", "-Wno-error=")
        p = subprocess.run([cc, flag, "-fsyntax-only", "-x", "c", "-"], input="int x;",
                           capture_output=True, text=True)
        if p.returncode == 0 and not p.stderr:
            flags.append(flag)
    return flags


def diagnostics(stderr):
    """Entries of GCC's -fdiagnostics-format=json output.

    GCC 13 writes one array. GCC 14 writes one array per diagnostic context, so a
    clean compile can print "[]\n[]\n". Accept successive arrays separated by
    whitespace and nothing else: any other output fails closed.
    """
    decoder, entries, i, n = json.JSONDecoder(), [], 0, len(stderr)
    while True:
        while i < n and stderr[i].isspace():
            i += 1
        if i == n:
            return entries
        try:
            value, i = decoder.raw_decode(stderr, i)
        except ValueError as e:
            raise RuntimeError(f"unsupported compiler diagnostics: {stderr[:400]}") from e
        if not isinstance(value, list) or not all(isinstance(x, dict) for x in value):
            raise RuntimeError(f"unsupported compiler diagnostics: {stderr[:400]}")
        entries.extend(value)


def compile_unit(cc, bits, tree, rel, obj, strict, extra=()):
    """Compile tree/rel to obj. Returns (ok, error categories, hazard sites)."""
    obj.parent.mkdir(parents=True, exist_ok=True)
    cmd = [cc, f"-m{bits}", *FLAGS, *strict, *extra, f"-I{tree / 'src/n64/include'}", f"-I{tree / 'src'}",
           "-fdiagnostics-format=json", str(tree / rel), "-o", str(obj)]
    p = subprocess.run(cmd, capture_output=True, text=True, env=dict(os.environ, LC_ALL="C"))
    errors, hazards = set(), Counter()
    seen = set()
    for entry in diagnostics(p.stderr):
        kind = entry["kind"]
        option = entry.get("option", "").replace("-Werror=", "-W")
        loc = (entry.get("locations") or [{}])[0].get("caret", {})
        key = (loc.get("file"), loc.get("line"), loc.get("column"), option)
        if kind in ("error", "fatal error"):
            errors.add(portability_audit.object_error(entry))
        elif kind == "warning" and key not in seen:
            seen.add(key)
            if option in HAZARD_OPTIONS:
                hazards[HAZARD_OPTIONS[option]] += 1
            elif "comparison between pointer and integer" in entry["message"]:
                hazards["pointer-int-compare"] += 1
    if bool(p.returncode) != bool(errors):
        raise RuntimeError(f"unexplained compiler exit {p.returncode}: {' '.join(cmd)}\n{p.stderr[:500]}")
    if errors and obj.exists():
        obj.unlink()
    return not errors, sorted(errors), dict(hazards)


def symbols(obj):
    """Defined and undefined global symbols of a host object."""
    out = subprocess.run(["nm", "-P", "--no-sort", str(obj)], capture_output=True, text=True, check=True).stdout
    defined, undefined = set(), set()
    for line in out.splitlines():
        parts = line.split()
        if len(parts) < 2:
            continue
        name, kind = parts[0], parts[1]
        if kind in ("U", "w", "v"):
            undefined.add(name)
        elif kind in "TDBRCVWG" or kind in ("S",):
            defined.add(name)
    return defined, undefined - defined


# ---------------------------------------------------------------------------
# Record layouts and their use


def record_layouts(root, cc):
    """layout_probe with the clang o32 target as reference, when clang is available."""
    clang = shutil.which("clang")
    return layout_probe.probe(root, None, cc, clang_target=clang)


TYPE_NAME = re.compile(r"(?:\b(?:struct|union|const|volatile)\s+)*([A-Za-z_]\w*)")
OFFSETOF = re.compile(r"(?:__builtin_offsetof|offsetof)\s*\(\s*(?:(?:struct|union|const|volatile)\s+)*([A-Za-z_]\w*)\s*,")


def base_type(qual):
    q = qual.replace("const ", "").replace("volatile ", "").strip()
    m = TYPE_NAME.match(q)
    return m[1] if m else None


def record_uses(clang, root, rel, records):
    """Aggregate types whose layout the unit's own function bodies depend on.

    access: member access, element indexing or pointer arithmetic over the type,
    sizeof, offsetof or an aggregate copy. reinterpret: a cast to a pointer to
    the type from an integer or from a pointer to another type.
    """
    cmd = [clang, "-target", "mips-unknown-linux-gnu", "-std=gnu99", "-ffreestanding", "-nostdinc",
           "-Isrc/n64/include", "-Isrc", "-fsyntax-only", "-w", "-Wno-error=implicit-function-declaration",
           "-Wno-error=int-conversion", "-Wno-error=incompatible-pointer-types",
           "-Xclang", "-ast-dump=json", str(rel)]
    p = subprocess.run(cmd, cwd=root, capture_output=True, text=True)
    if p.returncode:
        return None
    tree = json.loads(p.stdout)
    target = str(rel)
    access, reinterpret, unresolved = set(), set(), []
    state = {"file": None}
    texts = {}

    def offsetof_record(node):
        begin = (node.get("range") or {}).get("begin") or {}
        loc = begin.get("spellingLoc", begin)
        path = loc.get("file") or state["file"]
        if path is None or "offset" not in loc:
            return None
        if path not in texts:
            f = Path(root) / path
            texts[path] = f.read_text(errors="replace") if f.is_file() else ""
        m = OFFSETOF.match(texts[path], loc["offset"])
        return m[1] if m else None

    def note(node):
        for key in ("loc", "range"):
            loc = node.get(key) or {}
            for part in ([loc] if key == "loc" else [loc.get("begin") or {}]):
                part = part.get("expansionLoc", part)
                if "file" in part:
                    state["file"] = part["file"]

    def record_of(qual):
        name = base_type(qual or "")
        return name if name in records else None

    def walk(node, own):
        note(node)
        kind = node.get("kind")
        if own:
            t = (node.get("type") or {}).get("qualType", "")
            if kind == "MemberExpr" and node.get("inner"):
                bq = (node["inner"][0].get("type") or {}).get("qualType", "")
                r = record_of(bq)
                if r:
                    access.add(r)
            elif kind == "ArraySubscriptExpr":
                r = record_of(t) if t and "*" not in t else None
                if r:
                    access.add(r)
            elif kind == "UnaryExprOrTypeTraitExpr":
                r = record_of((node.get("argType") or {}).get("qualType", "")) or (
                    record_of((node["inner"][0].get("type") or {}).get("qualType", ""))
                    if node.get("inner") else None)
                if r:
                    access.add(r)
            elif kind == "OffsetOfExpr":
                # Clang's JSON gives only the integer result type, not the queried record.
                # Read the record from the spelled source; a failure leaves the unit unmeasured.
                r = offsetof_record(node)
                if r in records:
                    access.add(r)
                else:
                    unresolved.append("offsetof")
            elif kind == "BinaryOperator" and node.get("opcode") in ("+", "-", "+=", "-=") and t.endswith("*"):
                r = record_of(t)
                if r:
                    access.add(r)
            elif kind in ("UnaryOperator",) and node.get("opcode") in ("++", "--") and t.endswith("*"):
                r = record_of(t)
                if r:
                    access.add(r)
            elif kind == "CStyleCastExpr" and t.rstrip().endswith("*") and node.get("inner"):
                r = record_of(t)
                sub = (node["inner"][0].get("type") or {}).get("qualType", "")
                if r and record_of(sub) != r:
                    reinterpret.add(r)
            elif kind == "BinaryOperator" and node.get("opcode") == "=" and record_of(t) and "*" not in t:
                access.add(record_of(t))
        for child in node.get("inner", ()):
            walk(child, own)

    for top in tree.get("inner", ()):
        note(top)
        own = top.get("kind") == "FunctionDecl" and state["file"] == target and \
            any(c.get("kind") == "CompoundStmt" for c in top.get("inner", ()))
        if own:
            walk(top, True)
    return dict(access=sorted(access), reinterpret=sorted(reinterpret), unresolved=len(unresolved))


# ---------------------------------------------------------------------------
# Link graph


def link_graph(units, objects, targets):
    """Providers for every referenced symbol at one width, by kind."""
    providers = defaultdict(set)       # symbol -> units whose host-profile object defines it
    for unit, (defined, _) in objects.items():
        for s in defined:
            providers[s].add(unit)
    return providers


def classify_ref(sym, providers, all_defined, targets, helper=LIBGCC_HELPER):
    if sym in providers:
        return "c"
    if sym in all_defined:
        return "c-uncompiled"
    if sym in HOST_RUNTIME or helper.fullmatch(sym):
        return "host-runtime"
    t = targets.get(sym)
    if t:
        return t["kind"]
    return "unresolved"


ALLOWED = ("c", "host-runtime", "target-data")


def fixpoint(hard, deps, allowed=frozenset()):
    """Largest set of units with no remaining hard reference whose C dependencies are in the set."""
    closed = {u for u, h in hard.items() if not (h - allowed)}
    changed = True
    while changed:
        changed = False
        for u in list(closed):
            if not deps[u] <= closed:
                closed.discard(u)
                changed = True
    return closed


def closure(units, objects, providers, uncompiled_defs, targets, pending=frozenset()):
    """Units whose transitive references resolve to compiled C, target data or the runtime.

    pending: units compiled only with relaxed flags. They are providers in the graph,
    but each carries the hard blocker "c-uncompiled:<unit>" until it compiles.
    """
    refs = {}
    for unit, (defined, undefined) in objects.items():
        refs[unit] = {s: classify_ref(s, providers, uncompiled_defs, targets) for s in undefined}
        if unit in pending:
            refs[unit][unit] = "c-uncompiled"
    deps = {u: {p for s, k in r.items() if k == "c" for p in providers[s] if p != u} for u, r in refs.items()}
    hard = {u: {s for s, k in r.items() if k not in ALLOWED} for u, r in refs.items()}
    closed = fixpoint(hard, deps) - set(pending)
    # Blockers reachable from each unit, for ranking.
    reach, data = {}, set()
    for u in refs:
        seen, queue, missing, needs_data = {u}, deque([u]), set(), False
        while queue:
            v = queue.popleft()
            missing |= {(s, refs[v][s]) for s in hard[v]}
            needs_data = needs_data or any(k == "target-data" for k in refs[v].values())
            for w in deps[v]:
                if w not in seen:
                    seen.add(w)
                    queue.append(w)
        reach[u] = missing
        if needs_data and u in closed:
            data.add(u)     # the unit or anything it links against reads target data
    return closed, refs, deps, reach, data, hard


def components(deps):
    """Strongly connected components of the unit reference graph, largest first (iterative Tarjan)."""
    index, low, on, stack, out, counter = {}, {}, set(), [], [], [0]
    for root in sorted(deps):
        if root in index:
            continue
        work = [(root, iter(sorted(deps[root])))]
        index[root] = low[root] = counter[0]
        counter[0] += 1
        stack.append(root)
        on.add(root)
        while work:
            v, it = work[-1]
            for w in it:
                if w not in deps:
                    continue
                if w not in index:
                    index[w] = low[w] = counter[0]
                    counter[0] += 1
                    stack.append(w)
                    on.add(w)
                    work.append((w, iter(sorted(deps[w]))))
                    break
                if w in on:
                    low[v] = min(low[v], index[w])
            else:
                work.pop()
                if work:
                    low[work[-1][0]] = min(low[work[-1][0]], low[v])
                if low[v] == index[v]:
                    comp = []
                    while True:
                        w = stack.pop()
                        on.discard(w)
                        comp.append(w)
                        if w == v:
                            break
                    out.append(sorted(comp))
    return sorted(out, key=lambda c: (-len(c), c[0]))


def core_cycle(units, deps, hard, refs):
    """The largest mutually dependent group of units, what it needs and what depends on it."""
    comps = components(deps)
    core = set(comps[0]) if comps else set()
    rdeps = defaultdict(set)
    for u, ds in deps.items():
        for d in ds:
            rdeps[d].add(u)
    dependents, queue = set(), deque(core)
    while queue:
        v = queue.popleft()
        for w in rdeps[v]:
            if w not in core and w not in dependents:
                dependents.add(w)
                queue.append(w)
    needs = Counter(refs[u][s] for u in core for s in hard[u])
    distinct = defaultdict(set)
    for u in core:
        for s in hard[u]:
            distinct[refs[u][s]].add(s)
    indegree = Counter(d for u in core for d in deps[u] if d in core)
    return dict(units=len(core), functions=sum(len(units[u]["functions"]) for u in core if u in units),
                bytes=sum(units[u]["bytes"] for u in core if u in units),
                dependents=len(dependents), dependent_bytes=sum(units[u]["bytes"] for u in dependents if u in units),
                missing={k: len(v) for k, v in sorted(distinct.items())},
                needs={k: sorted(v) for k, v in sorted(distinct.items())},
                hubs=[dict(unit=u, referenced_by=n) for u, n in indegree.most_common(10)],
                components_over_1=sum(len(c) > 1 for c in comps), second=len(comps[1]) if len(comps) > 1 else 0)


def scenarios(units, hard, deps, reach, pending, refs):
    """Link-closed units if whole classes of blockers were supplied. Upper bounds by construction."""
    by_kind = defaultdict(set)
    for r in refs.values():
        for sym, kind in r.items():
            if kind not in ALLOWED:
                by_kind[kind].add(sym)
    sdk = by_kind.get("sdk", set()) | by_kind.get("context", set())
    code, pend = by_kind.get("target-code", set()), set(pending)
    plans = [("current", set()),
             ("C99 units compile (18 signature fixes)", pend),
             ("host platform layer (libultra, context switch)", sdk),
             ("both of the above", pend | sdk),
             ("all unrecovered code recovered", code),
             ("unrecovered code and platform layer", code | sdk),
             ("unrecovered code and C99 units", code | pend),
             ("everything above", pend | sdk | code | by_kind.get("unresolved", set()))]
    out = []
    for name, allowed in plans:
        closed = fixpoint(hard, deps, allowed) - (pend - allowed)
        out.append(dict(scenario=name, units=len(closed),
                        functions=sum(len(units[u]["functions"]) for u in closed if u in units),
                        bytes=sum(units[u]["bytes"] for u in closed if u in units)))
    return out


def greedy(units, hard, deps, reach, pending, steps=15):
    """Missing providers ordered by how many units each newly link-closes, in sequence.

    Each step supplies the one blocker (an unrecovered function, an SDK routine or
    a unit that does not compile yet) with the largest marginal gain, then repeats.
    A supplied blocker is assumed to bring no further missing references: the gains
    are upper bounds for unrecovered code, exact for SDK routines replaced by a host
    platform layer and for relaxed units whose references are already in the graph.
    """
    def weight(sel):
        return sum(units[u]["bytes"] for u in sel if u in units)
    allowed = set()
    current = fixpoint(hard, deps) - set(pending)
    out = []
    candidates = Counter()
    for u, miss in reach.items():
        if u not in current and u not in pending:
            for sym, kind in miss:
                candidates[(sym, kind)] += 1
    for _ in range(steps):
        best, best_gain, best_bytes = None, 0, 0
        for cand, bound in candidates.most_common():
            if bound <= best_gain or cand[0] in allowed:
                if bound <= best_gain:
                    break
                continue
            closed = fixpoint(hard, deps, allowed | {cand[0]}) - (set(pending) - (allowed | {cand[0]}))
            gain = len(closed) - len(current)
            if gain > best_gain or (gain == best_gain and best and weight(closed) > best_bytes):
                best, best_gain, best_bytes, best_closed = cand, gain, weight(closed), closed
        if not best:
            break
        allowed.add(best[0])
        new = best_closed - current
        out.append(dict(symbol=best[0], kind=best[1], units=len(new), functions=sum(
            len(units[u]["functions"]) for u in new if u in units), bytes=weight(new),
            cumulative_units=len(best_closed)))
        current = best_closed
    return out


def duplicate_definitions(objects):
    owners = defaultdict(set)
    for unit, (defined, _) in objects.items():
        for s in defined:
            owners[s].add(unit)
    return {s: sorted(u) for s, u in owners.items() if len(u) > 1}


def placeholders(data_syms, runtime_syms, lib, aliases=None):
    """--defsym bindings: target data always; C runtime always; libgcc helpers only without libgcc.

    aliases: {linker label: C definition} referenced by the linked code, bound to the definition.
    """
    bound = data_syms | (runtime_syms & HOST_RUNTIME) | (set() if lib else runtime_syms)
    return [f"-Wl,--defsym={s}=0x1000" for s in sorted(bound)] + \
        [f"-Wl,--defsym={a}={t}" for a, t in sorted((aliases or {}).items())] + (["-lgcc"] if lib else [])


def resolve_aliases(objects, targets):
    """Rewrite references to linker aliases of global C definitions. Returns (objects, used aliases)."""
    defined = set().union(*(d for d, _ in objects.values())) if objects else set()
    aliases = {a: t["target"] for a, t in targets.items()
               if t["kind"] == "c-alias" and t["target"] in defined and a not in defined}
    out, used = {}, {}
    for unit, (d, u) in objects.items():
        used[unit] = {a: aliases[a] for a in u if a in aliases}
        out[unit] = (d, {aliases.get(x, x) for x in u})
    return out, used, aliases


def real_link(cc, bits, objs, data_syms, work, runtime_syms, lib, aliases=None):
    """Link objects into a static, freestanding executable that is never run.

    Target data symbols and C runtime symbols are bound to placeholder addresses
    with --defsym: the link proves that code references resolve, not that the
    data exists. Returns (ok, first error lines).
    """
    out = work / f"link{bits}"
    rsp = work / f"link{bits}.rsp"
    rsp.write_text("\n".join([*map(str, objs), *placeholders(data_syms, runtime_syms, lib, aliases)]) + "\n")
    cmd = [cc, f"-m{bits}", "-nostdlib", "-static", "-no-pie", "-Wl,-e,0", "-Wl,--no-undefined",
           "-Wl,--no-warn-rwx-segments", f"@{rsp}", "-o", str(out)]
    p = subprocess.run(cmd, capture_output=True, text=True)
    return p.returncode == 0, p.stderr.strip().splitlines()[:20]


def lto_mismatches(cc, bits, tree, rels, data_syms, runtime_syms, work, strict, lib, aliases=None):
    """Compile the closed set with -flto and link it to compare declarations across units."""
    objs = []
    lto = work / f"lto{bits}"
    lto.mkdir(exist_ok=True)

    def one(rel):
        obj = lto / (Path(rel).stem + ".o")
        cmd = [cc, f"-m{bits}", "-std=gnu99", "-ffreestanding", "-nostdinc", "-fcommon", "-fgnu89-inline",
               "-fno-pic", "-fno-pie",
               "-O0", "-flto",
               "-w", *strict, f"-I{tree / 'src/n64/include'}", f"-I{tree / 'src'}", "-c",
               str(tree / rel), "-o", str(obj)]
        subprocess.run(cmd, check=True, capture_output=True)
        return obj
    with ThreadPoolExecutor(os.cpu_count() or 2) as pool:
        objs = list(pool.map(one, sorted(rels)))
    rsp = work / f"lto{bits}.rsp"
    rsp.write_text("\n".join([*map(str, objs), *placeholders(data_syms, runtime_syms, lib, aliases)]) + "\n")
    cmd = [cc, f"-m{bits}", "-nostdlib", "-static", "-no-pie", "-flto", "-O0", "-Wl,-e,0",
           "-Wl,--no-undefined", "-Wl,--no-warn-rwx-segments", "-Wlto-type-mismatch", "-Wodr",
           "-fdiagnostics-plain-output", f"@{rsp}", "-o", str(work / f"lto{bits}.out")]
    p = subprocess.run(cmd, capture_output=True, text=True)
    sites, mismatched = [], set()
    for line in p.stderr.splitlines():
        m = re.search(r"(?:^|/)(src/\S+?):(\d+):\d+: (warning|note): (.+?)(?: \[-W(lto-type-mismatch|odr)\])?$", line)
        if not m:
            continue
        site = f"{m[1]}:{m[2]}: {m[3]}: {m[4]}"
        if site not in sites:
            sites.append(site)
        if m[3] == "warning" and m[5]:
            name = re.findall(r"[\u2018']([^\u2019']+)[\u2019']", m[4])
            mismatched.add(name[0] if name else m[4])
    return dict(linked=p.returncode == 0, warnings=len(mismatched), symbols=sorted(mismatched), sites=sites[:80],
                errors=[l for l in p.stderr.splitlines() if " error:" in l][:10])


# ---------------------------------------------------------------------------
# Function granularity: one node per section, as a host link with --gc-sections sees it

SECTION_FLAGS = ["-ffunction-sections", "-fdata-sections", "-fno-asynchronous-unwind-tables", "-fno-unwind-tables"]
ALLOC = re.compile(r"\.(?:text|data|rodata|bss|sdata|sbss)(?:\.|$)")


def readelf(obj, flag):
    return subprocess.run(["readelf", flag, "-W", str(obj)], capture_output=True, text=True, check=True).stdout


def section_graph(obj):
    """Sections, symbols and per-section references of one relocatable object.

    Returns (functions: name -> section, defined: global name -> section,
    edges: section -> set of ("sec", section) | ("sym", global name)).
    """
    names = {}
    for m in re.finditer(r"^\s*\[\s*(\d+)\]\s+(\S+)", readelf(obj, "-S"), re.M):
        names[m[1]] = m[2]
    functions, defined, local = {}, {}, {}
    for line in readelf(obj, "-s").splitlines():
        parts = line.split()
        if len(parts) < 8 or not parts[0].rstrip(":").isdigit():
            continue
        kind, bind, ndx, name = parts[3], parts[4], parts[6], parts[7]
        if ndx == "COM":
            defined[name] = "COMMON." + name
            continue
        if not ndx.isdigit():
            continue
        sec = names.get(ndx)
        if not sec or not ALLOC.match(sec):
            continue
        if kind == "SECTION":
            local[sec] = sec
        elif bind in ("GLOBAL", "WEAK"):
            defined[name] = sec
        else:
            local[name] = sec
        if kind == "FUNC":
            functions[name] = sec
    edges = defaultdict(set)
    current = None
    for line in readelf(obj, "-r").splitlines():
        m = re.match(r"Relocation section '\.rela?(\S+)'", line)
        if m:
            current = m[1] if ALLOC.match(m[1]) else None
            continue
        parts = line.split()
        if current is None or len(parts) < 5 or not re.fullmatch(r"[0-9a-f]+", parts[0]):
            continue
        sym = parts[4]
        if sym in local:
            edges[current].add(("sec", local[sym]))
        elif sym in defined:
            edges[current].add(("sec", defined[sym]))
        else:
            edges[current].add(("sym", sym))
    for sec in set(local.values()) | set(defined.values()) | set(functions.values()):
        edges.setdefault(sec, set())
    return functions, defined, edges


def function_closure(units, sections, pending, uncompiled, targets):
    """Exact functions whose section and every section it transitively references resolve.

    Nodes are (unit, section). A unit compiled only with relaxed flags blocks each of its nodes.
    """
    providers = {}
    for unit, (_, defined, _) in sections.items():
        for name, sec in defined.items():
            providers.setdefault(name, (unit, sec))
    hard, deps = {}, {}
    for unit, (_, _, edges) in sections.items():
        for sec, refs in edges.items():
            node = (unit, sec)
            h, d = set(), set()
            if unit in pending:
                h.add(unit)
            for kind, ref in refs:
                if kind == "sec":
                    if ref != sec:
                        d.add((unit, ref))
                elif ref in providers:
                    d.add(providers[ref])
                else:
                    k = classify_ref(ref, {}, uncompiled, targets)
                    if k not in ALLOWED:
                        h.add(ref)
            hard[node], deps[node] = h, d
    closed = fixpoint(hard, deps)
    funcs, roots = set(), set()
    exact = {}
    for rel, u in units.items():
        for name in u["functions"]:
            exact[(rel, name)] = True
    for unit, (functions, defined, _) in sections.items():
        for name, sec in functions.items():
            if (unit, sec) in closed and (unit, name) in exact:
                funcs.add((unit, name))
                if name in defined:
                    roots.add(name)
    data = {ref for node in closed for kind, ref in sections[node[0]][2][node[1]]
            if kind == "sym" and ref not in providers and classify_ref(ref, {}, uncompiled, targets) == "target-data"}
    runtime = {ref for node in closed for kind, ref in sections[node[0]][2][node[1]]
               if kind == "sym" and ref not in providers and
               classify_ref(ref, {}, uncompiled, targets) == "host-runtime"}
    return funcs, roots, data, runtime


def gc_link(cc, bits, objs, roots, data_syms, runtime_syms, lib, work, aliases=None):
    """Link every object with --gc-sections from the closed roots. Kept sections must resolve."""
    rsp = work / f"gc{bits}.rsp"
    rsp.write_text("\n".join([*map(str, objs), *(f"-Wl,-u,{r}" for r in sorted(roots)),
                              *placeholders(data_syms, runtime_syms, lib, aliases)]) + "\n")
    cmd = [cc, f"-m{bits}", "-nostdlib", "-static", "-no-pie", "-Wl,-e,0", "-Wl,--gc-sections",
           "-Wl,--no-undefined", "-Wl,--no-warn-rwx-segments", f"@{rsp}", "-o", str(work / f"gc{bits}")]
    p = subprocess.run(cmd, capture_output=True, text=True)
    kept = set()
    if p.returncode == 0:
        out = subprocess.run(["nm", "-P", "--defined-only", str(work / f"gc{bits}")], capture_output=True,
                             text=True).stdout
        kept = {line.split()[0] for line in out.splitlines() if line.split()[1:2] and line.split()[1] in "Tt"}
    return p.returncode == 0, p.stderr.strip().splitlines()[:10], kept


# ---------------------------------------------------------------------------
# Behavior-verified registry


def load(path, name):
    """Import a module from the measured tree, so a milestone uses its own fixture lists."""
    import importlib.util
    if not path.is_file():
        return None
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    sys.path.insert(0, str(path.parent))
    try:
        spec.loader.exec_module(module)
    finally:
        sys.path.remove(str(path.parent))
    return module


def verified_registry(root):
    """Units and functions compared with an independent oracle by a fixture in the measured tree.

    Delta VI and VII list their production units and functions. Aurora I's audio
    fixture lists units; every exact function in them is exercised. A tree without
    these fixtures has a verified level of zero.
    """
    reg = []
    d6 = load(root / "tools/delta6_oracles.py", "nr_delta6_oracles")
    if d6 is not None and hasattr(d6, "PRODUCTION_UNITS"):
        reg.append(dict(source="Delta VI production_probe", widths=[32, 64],
                        units=list(d6.PRODUCTION_UNITS), functions=list(d6.PRODUCTION_FUNCTIONS)))
    d7 = load(root / "tools/delta7_oracles.py", "nr_delta7_oracles")
    for name, spec in (getattr(d7, "PRODUCTION", {}) or {}).items():
        # Selection is rejected by the target layout assertion at every 64-bit host.
        widths = [32] if name == "production_selection" else [32, 64]
        reg.append(dict(source=f"Delta VII {name}", widths=widths, units=list(spec["units"]),
                        functions=list(spec["functions"])))
    comp = root / "tests/host/components/run.py"
    if comp.is_file():
        text = comp.read_text()
        audio = re.findall(r'"(src/n64/[\w/]+\.c)"', text)
        m = re.search(r'audio_\{unit\}\.c"\s*for unit in \(([^)]*)\)', text)
        if m:
            audio += [f"src/n64/resident/audio/audio_{u}.c" for u in re.findall(r'"(\w+)"', m[1])]
        if audio:
            # The Windows CI job and both Linux compilers run it at 64 bits only.
            reg.append(dict(source="Aurora I audio", widths=[64], units=sorted(set(audio)), functions=None))
    return reg


# ---------------------------------------------------------------------------
# Measurement


def measure(root=Path("."), cc="gcc", jobs=None, link=True, lto=True, layouts=True):
    root = Path(root).resolve()
    jobs = jobs or os.cpu_count() or 2
    units = inventory(root)
    targets = target_symbols(root)
    strict = portability.strict_flags(cc)
    relaxed = relaxed_flags(cc)
    version = subprocess.check_output([cc, "--version"], text=True).splitlines()[0]
    clang = shutil.which("clang")
    clang_version = subprocess.check_output([clang, "--version"], text=True).splitlines()[0] if clang else None
    deps_lex = portability_audit.dependencies(root, {})[1]
    result = dict(schema=SCHEMA, method=METHOD, compiler=version, clang=clang_version, units=len(units),
                  flags=FLAGS + strict, widths={})

    layout = record_layouts(root, cc) if layouts else None
    # A size or member offset that differs is a layout hazard where the unit reads the record.
    # An alignment-only difference (Controller and Corner at -m32: o32 aligns long long to 8)
    # is listed but not flagged: offsets and sizes agree.
    divergent = {32: set(), 64: set()}
    aligned_only = {32: set(), 64: set()}
    records = set()
    if layout:
        for name, t in layout["types"].items():
            records.add(t["name"])
            for bits in WIDTHS:
                first = t.get(f"m{bits}_first_difference")
                if first == "<alignment>":
                    aligned_only[bits].add(t["name"])
                elif first:
                    divergent[bits].add(t["name"])
    uses = {}
    # Layout evidence needs both the record layouts and Clang's AST of every unit.
    layout_measured = bool(layout and clang and layout["summary"]["reference"] == "target_clang")
    if layout and clang:
        with ThreadPoolExecutor(jobs) as pool:
            for rel, u in zip(units, pool.map(lambda r: record_uses(clang, root, Path(r), records), units)):
                uses[rel] = u

    with tempfile.TemporaryDirectory() as temp:
        work = Path(temp)
        tree = work / "profile"
        removed = mirror(root, tree)
        per = {rel: dict(widths={}) for rel in units}
        for bits in WIDTHS:
            def both(rel):
                asis = compile_unit(cc, bits, root, rel, work / f"asis{bits}" / (Path(rel).stem + ".o"), strict)
                obj = work / f"host{bits}" / (Path(rel).stem + ".o")
                host = compile_unit(cc, bits, tree, rel, obj, strict)
                # Delta XI: symbol tables and the relaxed retry below are read in the
                # worker. The objects and the insertion order of `objects` are unchanged.
                syms = symbols(obj) if host[0] else None
                retry = None
                if not host[0] and host[1] == ["c-strictness"]:
                    o = work / f"relaxed{bits}" / (Path(rel).stem + ".o")
                    retry = symbols(o) if compile_unit(cc, bits, tree, rel, o, relaxed)[0] else None
                return rel, asis, host, syms, retry
            with ThreadPoolExecutor(jobs) as pool:
                compiled = list(pool.map(both, units))
            objects, uncompiled, pending = {}, set(), set()
            retried = {}
            for rel, asis, host, syms, retry in compiled:
                w = per[rel]["widths"].setdefault(str(bits), {})
                w["compile_as_is"], w["as_is_errors"] = asis[0], asis[1]
                w["compile_host"], w["host_errors"], w["hazards"] = host
                if host[0]:
                    objects[rel] = syms
                retried[rel] = retry
            # A unit that fails only GCC 14's default C99 errors still yields an object
            # without them. It joins the graph as a provider, blocked until it compiles.
            for rel in units:
                if rel in objects:
                    continue
                if per[rel]["widths"][str(bits)]["host_errors"] == ["c-strictness"]:
                    if retried[rel] is not None:
                        objects[rel] = retried[rel]
                        pending.add(rel)
                        continue
                uncompiled |= set(units[rel]["functions"])
            objects, alias_used, aliases = resolve_aliases(objects, targets)
            providers = link_graph(units, objects, targets)
            closed, refs, deps, reach, data_closed, hard = closure(units, objects, providers, uncompiled,
                                                                   targets, pending)
            order = greedy(units, hard, deps, reach, pending)
            plans = scenarios(units, hard, deps, reach, pending, refs)
            core = core_cycle(units, deps, hard, refs)
            lib = libgcc(cc, bits)[0]
            dups = duplicate_definitions(objects)
            link_ok, link_err, linked = None, [], set()
            closed_data = set().union(*({s for s, k in refs[u].items() if k == "target-data"} for u in closed)) \
                if closed else set()
            runtime = set().union(*({s for s, k in refs[u].items() if k == "host-runtime"} for u in closed)) \
                if closed else set()
            closed_aliases = {a: t for u in closed for a, t in alias_used[u].items()}
            if link and closed:
                objs = [work / f"host{bits}" / (Path(u).stem + ".o") for u in sorted(closed)]
                link_ok, link_err = real_link(cc, bits, objs, closed_data, work, runtime, lib, closed_aliases)
                linked = set(closed) if link_ok else set()
            lto_result = lto_mismatches(cc, bits, tree, closed, closed_data, runtime, work, strict, lib,
                                        closed_aliases) \
                if lto and closed else None
            # Function granularity: the same units compiled with one section per function and object.
            def sectioned(rel):
                obj = work / f"sec{bits}" / (Path(rel).stem + ".o")
                ok = compile_unit(cc, bits, tree, rel, obj, relaxed if rel in pending else strict, SECTION_FLAGS)[0]
                return rel, (section_graph(obj) if ok else None), obj
            with ThreadPoolExecutor(jobs) as pool:
                sec_done = list(pool.map(sectioned, sorted(objects)))
            sections = {}
            for rel, g, _ in sec_done:
                if g is not None:
                    functions_, defined_, edges_ = g
                    edges_ = {sec: {(k, aliases.get(r, r) if k == "sym" else r) for k, r in refs}
                              for sec, refs in edges_.items()}
                    sections[rel] = (functions_, defined_, edges_)
            fn_closed, fn_roots, fn_data, fn_runtime = function_closure(units, sections, pending, uncompiled, targets)
            fn_aliases = {a: t for a, t in aliases.items() if t in fn_roots}
            fn_link = None
            if link and fn_roots:
                objs = [o for rel, g, o in sec_done if g is not None and rel not in pending]
                ok, err, kept = gc_link(cc, bits, objs, fn_roots, fn_data, fn_runtime, lib, work, fn_aliases)
                fn_link = dict(ok=ok, errors=err, roots=len(fn_roots),
                               kept_functions=len({f for f in fn_closed if f[1] in kept}),
                               data_symbols=len(fn_data))
            for rel in units:
                per[rel]["widths"][str(bits)]["closed_functions"] = sorted(f[1] for f in fn_closed if f[0] == rel)
            for rel in units:
                w = per[rel]["widths"][str(bits)]
                w["link_closed"] = rel in closed
                w["linked"] = rel in linked
                w["needs_data"] = rel in data_closed
                w["relaxed_object"] = rel in pending
                if rel in refs:
                    w["references"] = dict(Counter(refs[rel].values()))
                    w["missing"] = sorted(f"{k}:{s}" for s, k in reach[rel])
            result["widths"][str(bits)] = dict(
                duplicates=dups, link=dict(attempted=bool(link and closed), ok=link_ok, errors=link_err,
                                           units=len(linked), data_symbols=len(closed_data),
                                           runtime_symbols=sorted(runtime),
                                           libgcc="linked" if lib else "placeholders: no libgcc for this width"),
                lto=lto_result, divergent_records=sorted(divergent[bits]),
                alignment_only_records=sorted(aligned_only[bits]), priorities=order,
                function_link=fn_link, aliases_resolved=len(aliases),
                aliases_unresolved=sorted(a for a, t in targets.items() if t["kind"] == "c-alias" and a not in aliases
                                          and a not in providers),
                scenarios=plans, core=core, relaxed_units=sorted(pending))

    # Hazards and platform coupling per unit and width.
    for rel, data in per.items():
        lex = deps_lex.get(rel, set())
        data["platform"] = sorted(k for k in PLATFORM if k in lex)
        data["register_bindings"] = removed.get(rel, 0)
        u = uses.get(rel)
        data["records"] = u
        for bits in WIDTHS:
            w = data["widths"][str(bits)]
            flags = set(w.get("hazards", {}))
            # Without layout evidence a unit can never count as clean.
            if not layout_measured or u is None or u.get("unresolved"):
                flags.add("layout-unmeasured")
            if u:
                if set(u["access"]) & divergent[bits]:
                    flags.add("divergent-layout")
                if set(u["reinterpret"]):
                    flags.add("reinterpret-cast")
            w["hazard_flags"] = sorted(flags)
    result["layouts"] = layout["summary"] if layout else None
    result["layout_evidence"] = "measured" if layout_measured else "unavailable"
    result["unit_detail"] = per
    result["inventory"] = {rel: dict(stem=u["stem"], subsystem=u["subsystem"], functions=len(u["functions"]),
                                     bytes=u["bytes"]) for rel, u in units.items()}
    result["verified"] = verified_registry(root)
    for v in result["verified"]:
        for unit in v["units"]:
            if unit in per:
                per[unit].setdefault("verified_widths", set()).update(v["widths"])
    for data in per.values():
        data["verified_widths"] = sorted(data.get("verified_widths", ()))
    result["summary"] = summarize(units, per, result["verified"], targets)
    return result


def summarize(units, per, verified, targets):
    """Ladder, blockers and subsystems."""
    def tally(selected):
        return dict(units=len(selected), functions=sum(len(units[u]["functions"]) for u in selected),
                    bytes=sum(units[u]["bytes"] for u in selected))

    ladder, blockers, subsystems = {}, {}, defaultdict(dict)
    verified_units = {b: set() for b in WIDTHS}
    verified_functions = {b: set() for b in WIDTHS}
    for v in verified:
        for b in v["widths"]:
            for unit in v["units"]:
                verified_units[b].add(unit)
            for fn in (v["functions"] if v["functions"] is not None else
                       [f for unit in v["units"] for f in units[unit]["functions"]]):
                verified_functions[b].add(fn)
    for bits in WIDTHS:
        k = str(bits)
        sel = lambda pred: [u for u, d in per.items() if pred(d["widths"][k], d)]  # noqa: E731
        asis = sel(lambda w, d: w["compile_as_is"])
        host = sel(lambda w, d: w["compile_host"])
        closed = sel(lambda w, d: w["link_closed"])
        linked = sel(lambda w, d: w["linked"])
        no_data = sel(lambda w, d: w["link_closed"] and not w["needs_data"])
        clean = sel(lambda w, d: w["link_closed"] and not w["hazard_flags"] and not d["platform"])
        clean_compile = sel(lambda w, d: w["compile_host"] and not w["hazard_flags"] and not d["platform"])
        ver = sorted(verified_units[bits])

        def fsel(pred):
            picked = [(u, f) for u, d in per.items() if pred(d["widths"][k], d)
                      for f in d["widths"][k].get("closed_functions", [])]
            return dict(units=len({u for u, _ in picked}), functions=len(picked),
                        bytes=sum(units[u]["sizes"].get(f, 0) for u, f in picked))
        ladder[k] = dict(
            source=tally(list(units)),
            compile_as_is=tally(asis), compile_host=tally(host),
            compile_host_clean=tally(clean_compile),
            link_closed=tally(closed), link_closed_without_data=tally(no_data),
            linked=tally(linked), link_closed_clean=tally(clean),
            function_link_closed=fsel(lambda w, d: True),
            function_link_closed_clean=fsel(lambda w, d: not w["hazard_flags"] and not d["platform"]),
            behavior_verified=dict(units=len(ver), functions=len(verified_functions[bits]),
                                   bytes=sum(units[u]["bytes"] for u in ver if u in units)),
        )
        # Compile blockers under the host profile.
        errs = Counter(e for u in per for e in per[u]["widths"][k]["host_errors"])
        sole = Counter(per[u]["widths"][k]["host_errors"][0] for u in per
                       if len(per[u]["widths"][k]["host_errors"]) == 1)
        asis_errs = Counter(e for u in per for e in per[u]["widths"][k]["as_is_errors"])
        # Link blockers: every missing provider reachable from a compiled, unclosed unit.
        by_symbol = defaultdict(set)
        by_kind = defaultdict(set)
        sole_kind, sole_symbol = Counter(), Counter()
        for u in host:
            w = per[u]["widths"][k]
            if w["link_closed"]:
                continue
            missing = w.get("missing", [])
            kinds = {m.split(":", 1)[0] for m in missing}
            for m in missing:
                by_symbol[m].add(u)
                by_kind[m.split(":", 1)[0]].add(u)
            if len(kinds) == 1:
                sole_kind[next(iter(kinds))] += 1
            if len(missing) == 1:
                sole_symbol[missing[0]] += 1
        top = sorted(by_symbol.items(), key=lambda kv: (-len(kv[1]), kv[0]))[:40]
        hazards = Counter(f for u in closed for f in per[u]["widths"][k]["hazard_flags"])
        platform = Counter(p for u in closed for p in per[u]["platform"])
        blockers[k] = dict(
            compile_as_is=dict(asis_errs.most_common()),
            compile_host=dict(errs.most_common()), compile_host_sole=dict(sole.most_common()),
            link_by_kind={kk: tally(sorted(v)) for kk, v in sorted(by_kind.items(), key=lambda kv: -len(kv[1]))},
            link_sole_kind=dict(sole_kind.most_common()),
            link_symbols=[dict(symbol=s.split(":", 1)[1], kind=s.split(":", 1)[0], **tally(sorted(v)),
                               sole=sole_symbol.get(s, 0),
                               address=(targets.get(s.split(":", 1)[1]) or {}).get("address"))
                          for s, v in top],
            hazards_in_closed=dict(hazards.most_common()), platform_in_closed=dict(platform.most_common()),
        )
        groups = defaultdict(list)
        for u, info in units.items():
            groups[info["subsystem"]].append(u)
        for g, members in groups.items():
            w = lambda u: per[u]["widths"][k]  # noqa: E731
            subsystems[g][k] = dict(units=len(members),
                                    functions=sum(len(units[u]["functions"]) for u in members),
                                    bytes=sum(units[u]["bytes"] for u in members),
                                    compile_as_is=sum(w(u)["compile_as_is"] for u in members),
                                    compile_host=sum(w(u)["compile_host"] for u in members),
                                    link_closed=sum(w(u)["link_closed"] for u in members),
                                    link_closed_bytes=sum(units[u]["bytes"] for u in members if w(u)["link_closed"]),
                                    clean=sum(w(u)["link_closed"] and not w(u)["hazard_flags"]
                                              and not per[u]["platform"] for u in members),
                                    verified=sum(u in verified_units[bits] for u in members))
    return dict(ladder=ladder, blockers=blockers, subsystems=dict(sorted(subsystems.items())))


# ---------------------------------------------------------------------------
# Output


HISTORY = ROOT / "tracker/records/native-readiness.tsv"
LEVELS = ("compile_as_is", "compile_host", "link_closed", "linked", "link_closed_clean", "behavior_verified")
COUNTS = ["units", "exact_functions", "exact_bytes",
          *[f"{level}_{bits}" for level in LEVELS for bits in WIDTHS],
          *[f"link_closed_{what}_{bits}" for what in ("functions", "bytes") for bits in WIDTHS],
          *[f"function_closed_{what}_{bits}" for what in ("functions", "bytes", "clean_functions") for bits in WIDTHS],
          "core_units", "core_bytes", "core_missing_code", "core_missing_sdk", "core_missing_c",
          "lto_mismatches_32", "lto_mismatches_64", "layout_divergent_32", "layout_divergent_64"]
FIELDS = ["milestone", "pr", "revision", "method", "compiler", "clang", *COUNTS]


def history_row(result):
    """The tracker ledger row (tracker/records/native-readiness.tsv) for one measurement.

    The clean counts need layout evidence, so a run without it has no ledger row.
    """
    if result.get("layout_evidence") != "measured":
        raise ValueError("layout evidence unavailable: clean counts are not measured, so there is no ledger row")
    lad = result["summary"]["ladder"]
    row = dict(units=result["units"], exact_functions=lad["64"]["source"]["functions"],
               exact_bytes=lad["64"]["source"]["bytes"])
    for bits in map(str, WIDTHS):
        for level in LEVELS:
            row[f"{level}_{bits}"] = lad[bits][level]["units"]
        row[f"link_closed_functions_{bits}"] = lad[bits]["link_closed"]["functions"]
        row[f"link_closed_bytes_{bits}"] = lad[bits]["link_closed"]["bytes"]
        row[f"function_closed_functions_{bits}"] = lad[bits]["function_link_closed"]["functions"]
        row[f"function_closed_bytes_{bits}"] = lad[bits]["function_link_closed"]["bytes"]
        row[f"function_closed_clean_functions_{bits}"] = lad[bits]["function_link_closed_clean"]["functions"]
        lto = result["widths"][bits]["lto"]
        row[f"lto_mismatches_{bits}"] = lto["warnings"] if lto else 0
        row[f"layout_divergent_{bits}"] = len(result["widths"][bits]["divergent_records"])
    core = result["widths"]["64"]["core"]
    row.update(core_units=core["units"], core_bytes=core["bytes"],
               core_missing_code=core["missing"].get("target-code", 0),
               core_missing_sdk=core["missing"].get("sdk", 0) + core["missing"].get("context", 0),
               core_missing_c=core["missing"].get("c-uncompiled", 0))
    return row


def read_history():
    if not HISTORY.is_file():
        return []
    with HISTORY.open(newline="") as f:
        return list(csv.DictReader(f, delimiter="\t"))


def record(specs, cc, jobs):
    """Measure merged trees in temporary worktrees and update the ledger. Nothing in them changes."""
    rows = {(r["revision"], r["method"]): r for r in read_history()}
    for spec in specs:
        label, pr, sha = spec.rsplit(":", 2)
        if not (pr.isdigit() and re.fullmatch("[0-9a-f]{40}", sha) and label):
            raise SystemExit(f"{spec}: expected LABEL:PR:FULL_SHA of a merged pull request")
        subprocess.run(["git", "cat-file", "-e", sha + "^{commit}"], cwd=ROOT, check=True)
        with tempfile.TemporaryDirectory() as temp:
            tree = Path(temp) / "tree"
            subprocess.run(["git", "worktree", "add", "--detach", "-q", str(tree), sha], cwd=ROOT, check=True)
            try:
                result = measure(tree, cc, jobs)
            finally:
                subprocess.run(["git", "worktree", "remove", "--force", str(tree)], cwd=ROOT, check=True)
        row = dict(milestone=label, pr=pr, revision=sha, method=METHOD, compiler=result["compiler"],
                   clang=result["clang"] or "", **history_row(result))
        rows[(sha, METHOD)] = row
        print(label, {k: row[k] for k in COUNTS})
    with HISTORY.open("w", newline="") as f:
        w = csv.DictWriter(f, FIELDS, delimiter="\t", lineterminator="\n")
        w.writeheader()
        w.writerows(sorted(rows.values(), key=lambda r: (int(r["pr"]), r["method"])))
    print(HISTORY)


def report(result):
    lines = [f"Native readiness {result['method']} · {result['compiler']} · {result['units']} units"]
    if result.get("layout_evidence") != "measured":
        lines.append("Layout evidence unavailable: every unit is flagged layout-unmeasured and no unit counts as clean.")
    lad = result["summary"]["ladder"]
    names = [("source", "C units"), ("compile_as_is", "compile, unmodified"),
             ("compile_host", "compile, host profile"), ("compile_host_clean", "  and no hazard or platform flag"),
             ("link_closed", "link-closed (C, data image, runtime)"),
             ("link_closed_without_data", "  without target data"), ("linked", "linked by GNU ld"),
             ("link_closed_clean", "  link-closed, no hazard or platform flag"),
             ("function_link_closed", "function sections link-closed (units with any)"),
             ("function_link_closed_clean", "  in units with no hazard or platform flag"),
             ("behavior_verified", "behavior-verified by fixtures")]
    lines.append(f"{'level':44s} {'-m32 units/fns/bytes':>26s} {'-m64 units/fns/bytes':>26s}")
    for key, label in names:
        cells = [f"{lad[b][key]['units']:5d} {lad[b][key]['functions']:5d} {lad[b][key]['bytes']:8d}"
                 for b in ("32", "64")]
        lines.append(f"{label:44s} {cells[0]:>26s} {cells[1]:>26s}")
    for bits in ("32", "64"):
        b = result["summary"]["blockers"][bits]
        w = result["widths"][bits]
        lines.append(f"-m{bits}: host-profile compile errors {b['compile_host']} (sole {b['compile_host_sole']})")
        lines.append(f"-m{bits}: link blockers by kind " +
                     ", ".join(f"{k} {v['units']}u" for k, v in b["link_by_kind"].items()) +
                     f"; sole kind {b['link_sole_kind']}")
        fl = w.get("function_link") or {}
        lines.append(f"-m{bits}: --gc-sections link {fl.get('ok')} from {fl.get('roots')} roots, "
                     f"{fl.get('kept_functions')} closed exact functions kept, {fl.get('data_symbols')} data placeholders")
        lines.append(f"-m{bits}: real link {w['link']['ok']} ({w['link']['units']} units, "
                     f"{w['link']['data_symbols']} data placeholders); LTO "
                     f"{(w['lto'] or {}).get('warnings')} declaration mismatches; "
                     f"{len(w['duplicates'])} duplicate definitions; divergent records {len(w['divergent_records'])}")
        c = w["core"]
        lines.append(f"-m{bits}: core cycle {c['units']} units {c['functions']} fns {c['bytes']} B, "
                     f"{c['dependents']} dependent units; needs {c['missing']}; hubs "
                     + ", ".join(f"{Path(h['unit']).stem}({h['referenced_by']})" for h in c["hubs"][:5]))
        for sc in w["scenarios"]:
            lines.append(f"    what if: {sc['scenario']:42s} {sc['units']:5d} units {sc['functions']:5d} fns "
                         f"{sc['bytes']:7d} B")
        lines.append(f"-m{bits}: marginal priorities (units newly link-closed, cumulative):")
        for s in w["priorities"][:15]:
            lines.append(f"    +{s['units']:3d} units {s['bytes']:6d} B -> {s['cumulative_units']:4d}  "
                         f"{s['kind']:12s} {s['symbol']}")
    return "\n".join(lines)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--cc", default="gcc", help="host GCC with -m32 and -m64")
    ap.add_argument("-j", "--jobs", type=int, default=None)
    ap.add_argument("-o", "--output", default=str(OUT))
    ap.add_argument("--no-link", action="store_true", help="skip the GNU ld and LTO links")
    ap.add_argument("--no-layouts", action="store_true", help="skip record layouts and AST use")
    ap.add_argument("--row", action="store_true", help="print the tracker ledger row as JSON")
    ap.add_argument("--at", action="append", metavar="LABEL:PR:SHA",
                    help="measure a merged tree in a temporary worktree and add its ledger row")
    args = ap.parse_args(argv)
    if args.at:
        record(args.at, args.cc, args.jobs)
        return 0
    if not Path("src").is_dir():
        ap.error("run at the repository root")
    result = measure(Path("."), args.cc, args.jobs, link=not args.no_link, lto=not args.no_link,
                     layouts=not args.no_layouts)
    out = Path(args.output)
    out.parent.mkdir(exist_ok=True)
    out.write_text(json.dumps(result, indent=1, sort_keys=True) + "\n")
    print(report(result))
    if args.row:
        try:
            print(json.dumps(history_row(result), sort_keys=True))
        except ValueError as exc:
            print(f"no ledger row: {exc}", file=sys.stderr)
            return 3
    print(out)
    return 0


if __name__ == "__main__":
    sys.exit(main())
