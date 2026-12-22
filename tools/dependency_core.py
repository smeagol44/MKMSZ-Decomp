"""The native dependency core at function granularity, with every blocker classified. Media-free.

Operation Delta IX. Delta VIII (tools/native_readiness.py) found one mutually
dependent group of 363 units that closes only when 25 unrecovered functions,
28 platform routines and 9 C99 units are all supplied. This tool reassesses
that core and sorts every blocker into one of three kinds:

reverse engineering  game code that exists only as target instructions.
portability          a known host technique removes it: a platform layer for
                     libultra, the C library and the context switch; the host
                     compiler runtime for 64-bit arithmetic helpers; generated
                     prototypes for the units that GCC 14 rejects as C99.
artifact             a property of the earlier measurement, not of the code:
                     several labels for one address counted as several
                     functions, SDK routines the manifests do not name yet
                     counted as game code, units as the node of the core,
                     whole records as the unit of a layout hazard.

It measures, at -m32 and -m64:

1. Host profile v2. Delta VIII's host profile plus prototypes generated from
   each callee's own definition (gcc -aux-info), inserted into the temporary
   copy of the units that call it undeclared. GCC 2.7.2 accepted the C89
   conversions that GCC 14 rejects; they stay warnings here and become
   hazard flags. Production files are never modified.
2. The function-level graph: one node per section of a -ffunction-sections
   object, the strongly connected core and what it needs, by class and by
   distinct address (experiments/delta9/platform_identities.tsv, verified by
   tools/platform_identity.py against the user's ROM).
3. Scenarios: exact functions link-closed under each combination of
   portability classes, the portability ceiling (everything except reverse
   engineering), and every unrecovered game function ranked by what it
   unlocks once the ceiling is reached.
4. Declaration agreement over the whole tree from Clang's AST, each disagreement
   classified by its ABI effect at each width, cross-checked with a GCC LTO
   link of every unit.
5. Layout use at member granularity: which units read a member whose offset
   differs, or depend on the size of a record whose size differs, against
   Delta VIII's record-level flag.
6. A full-tree link proof: every host-profile v2 object linked together with
   --no-undefined, each non-C reference bound to a placeholder of its class.

Nothing is executed and no ROM is read. Counts are functions, units or bytes at
one level and must not be added into one score. See docs/campaigns/delta/delta9.md.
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

import native_readiness as nr  # noqa: E402
import platform_identity  # noqa: E402
import portability  # noqa: E402

SCHEMA = 1
METHOD = "delta9-v1"
OUT = Path("build/dependency-core.json")
HISTORY = ROOT / "tracker/records/dependency-core.tsv"
IDENTITIES = ROOT / "experiments/delta9/platform_identities.tsv"
WIDTHS = nr.WIDTHS

# Blocker classes. "allowed" classes never block a link: they are compiled C,
# the host C runtime or target data that a data image supplies.
ALLOWED = ("c", "host-runtime", "target-data")
REVERSE = "reverse-engineering"
PLATFORM = "platform"           # libultra, the C library, interrupt and context routines
RUNTIME = "runtime"             # compiler runtime helpers of the target build
C99 = "c99"                     # a unit that compiles only after host profile v2
UNCOMPILED = "uncompiled"       # a unit that does not compile even then
UNRESOLVED = "unresolved"
PORTABILITY = (PLATFORM, RUNTIME, C99)
IDENTITY_CLASS = {"libultra": PLATFORM, "libc": PLATFORM, "interrupt": PLATFORM, "runtime": RUNTIME}

# C89 conversions that GCC 2.7.2 accepted and GCC 14 rejects by default. Under
# host profile v2 they are warnings, recorded as hazard flags, never errors.
DOWNGRADED = {"-Werror=int-conversion": "int-conversion",
              "-Werror=incompatible-pointer-types": "incompatible-pointer"}


# ---------------------------------------------------------------------------
# Providers: one canonical key per address, one class per key


def canonical_providers(root, targets, identities):
    """{label: dict(key, cls, name)} for every linker label that is not C.

    The key is the address in its scope, so two labels for one routine
    (animation_advance and func_800304C0) are one provider.
    """
    sdk_ranges = nr.ranges(root, "config/sdk.tsv", "config/sdk_external.tsv")
    context_ranges = nr.ranges(root, "config/context.tsv")
    sdk_starts = {n: a for a, _, n in sdk_ranges}
    out = {}
    for label, t in targets.items():
        kind = t["kind"]
        if kind == "c-alias":
            continue
        addr = int(t["address"], 16) if t["address"] else sdk_starts.get(label)
        scope = t["scope"]
        if kind in ("sdk", "context"):
            rng = next(((a, n) for a, e, n in (sdk_ranges if kind == "sdk" else context_ranges)
                        if addr is not None and a <= addr < e), None)
            name = rng[1] if rng else label
            out[label] = dict(key=f"{kind}:{name}", cls=PLATFORM, name=name, kind=kind,
                              address=f"{rng[0]:08X}" if rng else None)
        elif kind == "target-code":
            ident = identities.get(("global" if scope == "global" else scope, addr))
            key = f"{scope}:{addr:08X}"
            if ident:
                out[label] = dict(key=key, cls=IDENTITY_CLASS[ident["class"]], name=ident["name"],
                                  kind=f"identified-{ident['class']}", address=f"{addr:08X}")
            else:
                out[label] = dict(key=key, cls=REVERSE, name=label, kind="target-code", address=f"{addr:08X}")
        else:
            out[label] = dict(key=f"data:{label}", cls="target-data", name=label, kind=kind,
                              address=t["address"])
    return out


def classify(sym, c_defined, pending_units, uncompiled_defs, canon):
    """(class, key) of one referenced symbol, given the compiled C providers."""
    if sym in c_defined:
        unit = c_defined[sym]
        return (C99, unit) if unit in pending_units else ("c", unit)
    if sym in uncompiled_defs:
        return (UNCOMPILED, uncompiled_defs[sym])
    if sym in nr.HOST_RUNTIME or nr.LIBGCC_HELPER.fullmatch(sym):
        return ("host-runtime", sym)
    p = canon.get(sym)
    if p:
        return (p["cls"], p["key"])
    return (UNRESOLVED, sym)


# ---------------------------------------------------------------------------
# Host profile v2: generated prototypes for implicit declarations


IMPLICIT = re.compile(r"implicit declaration of function [\u2018']([A-Za-z_]\w*)[\u2019']")
INCLUDE_LINE = re.compile(r"^\s*#\s*include\b.*$", re.M)


def compile_v2(cc, bits, tree, rel, obj, flags, extra=()):
    """nr.compile_unit with the downgraded C89 conversions counted as hazards."""
    obj.parent.mkdir(parents=True, exist_ok=True)
    cmd = [cc, f"-m{bits}", *nr.FLAGS, *flags, *extra, f"-I{tree / 'src/n64/include'}", f"-I{tree / 'src'}",
           "-fdiagnostics-format=json", str(tree / rel), "-o", str(obj)]
    p = subprocess.run(cmd, capture_output=True, text=True, env=dict(os.environ, LC_ALL="C"))
    errors, hazards, implicit, seen = set(), Counter(), [], set()
    import portability_audit
    for entry in nr.diagnostics(p.stderr):
        option = entry.get("option", "")
        loc = (entry.get("locations") or [{}])[0].get("caret", {})
        key = (loc.get("file"), loc.get("line"), loc.get("column"), option)
        if entry["kind"] in ("error", "fatal error"):
            errors.add(portability_audit.object_error(entry))
            m = IMPLICIT.search(entry["message"])
            if m:
                implicit.append(m[1])
        elif entry["kind"] == "warning" and key not in seen:
            seen.add(key)
            opt = option.replace("-Werror=", "-W")
            if opt in nr.HAZARD_OPTIONS:
                hazards[nr.HAZARD_OPTIONS[opt]] += 1
            elif opt in ("-Wint-conversion", "-Wincompatible-pointer-types"):
                hazards[DOWNGRADED["-Werror=" + opt[2:]]] += 1
            elif "comparison between pointer and integer" in entry["message"]:
                hazards["pointer-int-compare"] += 1
    if bool(p.returncode) != bool(errors):
        raise RuntimeError(f"unexplained compiler exit {p.returncode}: {' '.join(cmd)}\n{p.stderr[:500]}")
    if errors and obj.exists():
        obj.unlink()
    return not errors, sorted(errors), dict(hazards), sorted(set(implicit))


def v2_flags(strict):
    """Strict flags with the C89 conversions downgraded to warnings (implicit declarations stay errors)."""
    out = [f for f in strict if f not in DOWNGRADED]
    for f in DOWNGRADED:
        if f in strict:
            out += [f.replace("-Werror=", "-Wno-error="), f.replace("-Werror=", "-W")]
    return out


def prototype(cc, tree, definer, name, work):
    """The prototype of name from its defining unit, via gcc -aux-info, or None."""
    aux = work / "aux" / (Path(definer).stem + ".h")
    aux.parent.mkdir(parents=True, exist_ok=True)
    if not aux.exists():
        subprocess.run([cc, "-m32", "-std=gnu99", "-ffreestanding", "-nostdinc", "-fsyntax-only", "-fcommon",
                        "-fgnu89-inline", "-w", f"-I{tree / 'src/n64/include'}", f"-I{tree / 'src'}",
                        "-aux-info", str(aux), str(tree / definer)], capture_output=True, text=True)
    if not aux.exists():
        return None
    for line in aux.read_text(errors="replace").splitlines():
        m = re.match(r"/\* (\S+):\d+:N?[NOI]?F \*/ (.+?;)", line)
        if m and m[1].endswith("/" + definer) and re.search(rf"\b{re.escape(name)}\s*\(", m[2]):
            return m[2]
    return None


RETURN_POINTER = re.compile(r"\*\s*[A-Za-z_]\w*\s*\(")


def apply_prototypes(tree, rel, protos):
    """Insert generated prototypes after the unit's last #include, keeping later line numbers."""
    path = tree / rel
    text = path.read_text(errors="replace")
    last = None
    for m in INCLUDE_LINE.finditer(text):
        last = m
    block = "\n/* host profile v2: generated prototypes */\n" + "\n".join(protos) + "\n"
    if last is None:
        line = 1
        text = block + f"#line 1\n" + text
    else:
        line = text.count("\n", 0, last.end()) + 2
        text = text[:last.end()] + block + f"#line {line}\n" + text[last.end() + 1:]
    path.write_text(text)


# ---------------------------------------------------------------------------
# Function graph


def section_nodes(units, sections, pending, uncompiled_defs, canon):
    """Nodes (unit, section) with C dependencies and classified hard references."""
    c_defined = {}
    for unit, (_, defined, _) in sections.items():
        for name in defined:
            c_defined.setdefault(name, unit)
    providers = {}
    for unit, (_, defined, _) in sections.items():
        for name, sec in defined.items():
            providers.setdefault(name, (unit, sec))
    hard, deps = {}, {}
    data_refs = defaultdict(set)
    for unit, (_, _, edges) in sections.items():
        for sec, refs in edges.items():
            node = (unit, sec)
            h, d = set(), set()
            if unit in pending:
                h.add((C99, unit))
            for kind, ref in refs:
                if kind == "sec":
                    if ref != sec:
                        d.add((unit, ref))
                    continue
                cls, key = classify(ref, c_defined, set(), uncompiled_defs, canon)
                if cls == "c":
                    d.add(providers[ref])
                elif cls == "target-data":
                    data_refs[node].add(key)
                elif cls != "host-runtime":
                    h.add((cls, key))
            hard[node], deps[node] = h, d
    exact = {}
    for unit, (functions, _, _) in sections.items():
        names = set(units[unit]["functions"])
        for name, sec in functions.items():
            if name in names:
                exact[(unit, sec)] = (name, units[unit]["sizes"].get(name, 0))
    return hard, deps, exact, data_refs


def closed_nodes(hard, deps, allowed_classes=(), allowed_keys=()):
    allowed_classes, allowed_keys = set(allowed_classes), set(allowed_keys)
    ok = {n for n, h in hard.items() if all(c in allowed_classes or k in allowed_keys for c, k in h)}
    return nr.fixpoint({n: set() for n in ok} | {n: {1} for n in hard if n not in ok}, deps)


def tally(nodes, exact, units_of=None):
    fns = [exact[n] for n in nodes if n in exact]
    return dict(functions=len(fns), bytes=sum(s for _, s in fns), units=len({n[0] for n in nodes if n in exact}))


def reach_needs(hard, deps):
    """Every hard blocker reachable from each node, via the condensation of the graph."""
    comps = nr.components(deps)
    comp_of = {n: i for i, c in enumerate(comps) for n in c}
    memo = {}

    def comp_needs(i):
        if i in memo:
            return memo[i]
        stack = [(i, False)]
        while stack:
            j, done = stack.pop()
            if j in memo:
                continue
            outs = {comp_of[w] for n in comps[j] for w in deps[n] if w in comp_of and comp_of[w] != j}
            if not done:
                stack.append((j, True))
                stack.extend((o, False) for o in outs if o not in memo)
                continue
            s = set().union(*(hard[n] for n in comps[j]))
            for o in outs:
                s |= memo[o]
            memo[j] = frozenset(s)
        return memo[i]
    return {n: comp_needs(comp_of[n]) for n in hard}, comps


def function_core(comps, exact, needs, deps):
    """The largest strongly connected group of exact functions and what it needs."""
    best = max(comps, key=lambda c: (sum(n in exact for n in c), len(c))) if comps else []
    core = set(best)
    rdeps = defaultdict(set)
    for n, ds in deps.items():
        for d in ds:
            rdeps[d].add(n)
    dependents, queue = set(), deque(core)
    while queue:
        v = queue.popleft()
        for w in rdeps[v]:
            if w not in core and w not in dependents:
                dependents.add(w)
                queue.append(w)
    need = needs[next(iter(core))] if core else frozenset()
    by_class = defaultdict(set)
    for c, k in need:
        by_class[c].add(k)
    hubs = Counter(d for n in core for d in deps[n] if d in core and d != n)
    t = tally(core, exact)
    return dict(functions=t["functions"], bytes=t["bytes"], units=t["units"],
                dependents=tally(dependents, exact)["functions"],
                needs={c: sorted(v) for c, v in sorted(by_class.items())},
                missing={c: len(v) for c, v in sorted(by_class.items())},
                hubs=[dict(function=exact[n][0], unit=n[0], referenced_by=k) for n, k in hubs.most_common(12)
                      if n in exact][:8])


def scenarios(hard, deps, exact):
    plans = [("nothing supplied", ()),
             ("host runtime helpers", (RUNTIME,)),
             ("platform layer", (PLATFORM,)),
             ("platform layer and runtime helpers (portability ceiling)", (PLATFORM, RUNTIME)),
             ("everything, including reverse engineering", (PLATFORM, RUNTIME, REVERSE, UNRESOLVED, C99,
                                                             UNCOMPILED))]
    return [dict(scenario=name, allowed=list(allowed), **tally(closed_nodes(hard, deps, allowed), exact))
            for name, allowed in plans]


def rank_reverse(hard, deps, exact, needs, sizes, ceiling, steps=25):
    """Unrecovered game functions by the exact functions each unlocks beyond the portability ceiling.

    Each step supplies the function with the largest marginal gain, then repeats.
    A supplied function is assumed to bring no new missing reference: the gains
    are upper bounds. Also reported: how many still-blocked functions reach each one.
    """
    base = closed_nodes(hard, deps, ceiling)
    blocked = [n for n in exact if n not in base]
    reach = Counter(k for n in blocked for c, k in needs[n] if c == REVERSE)
    sole = Counter()
    for n in blocked:
        re_keys = {k for c, k in needs[n] if c == REVERSE}
        others = {c for c, k in needs[n] if c not in (REVERSE,) and c not in ceiling}
        if len(re_keys) == 1 and not others:
            sole[next(iter(re_keys))] += 1
    out, chosen, current = [], set(), base
    candidates = [k for k, _ in reach.most_common()]
    for _ in range(min(steps, len(candidates))):
        best, gain, best_closed = None, -1, None
        for k in candidates:
            if k in chosen or reach[k] <= gain:
                continue
            closed = closed_nodes(hard, deps, ceiling, chosen | {k})
            g = len([n for n in closed if n in exact]) - len([n for n in current if n in exact])
            if g > gain:
                best, gain, best_closed = k, g, closed
        if best is None:
            break
        chosen.add(best)
        new = [n for n in best_closed if n in exact and n not in current]
        out.append(dict(key=best, size=sizes.get(best), unlocks=len(new),
                        unlocked_bytes=sum(exact[n][1] for n in new), reached_by=reach[best],
                        sole_blocker_of=sole[best],
                        cumulative=len([n for n in best_closed if n in exact])))
        current = best_closed
    every = [dict(key=k, size=sizes.get(k), reached_by=reach[k], sole_blocker_of=sole[k]) for k in candidates]
    return out, every


# ---------------------------------------------------------------------------
# Clang AST: member-level layout use and declarations


def ast_pass(clang, root, rel, records):
    """Member accesses, size-dependent uses and external declarations of one unit."""
    cmd = [clang, "-target", "mips-unknown-linux-gnu", "-std=gnu99", "-ffreestanding", "-nostdinc",
           "-Isrc/n64/include", "-Isrc", "-fsyntax-only", "-w", "-Wno-error=implicit-function-declaration",
           "-Wno-error=int-conversion", "-Wno-error=incompatible-pointer-types",
           "-Xclang", "-ast-dump=json", str(rel)]
    p = subprocess.run(cmd, cwd=root, capture_output=True, text=True)
    if p.returncode:
        return None
    tree = json.loads(p.stdout)
    target = str(rel)
    members, sizes, decls = Counter(), Counter(), []
    typedefs = {}
    state = {"file": None}

    def note(node):
        for key in ("loc", "range"):
            loc = node.get(key) or {}
            for part in ([loc] if key == "loc" else [loc.get("begin") or {}]):
                part = part.get("expansionLoc", part)
                if "file" in part:
                    state["file"] = part["file"]

    def record_of(qual):
        name = nr.base_type(qual or "")
        return name if name in records else None

    def qt(node):
        t = node.get("type") or {}
        return t.get("desugaredQualType") or t.get("qualType", "")

    def declare(node, scope):
        kind = node.get("kind")
        if kind not in ("FunctionDecl", "VarDecl") or not node.get("name"):
            return
        storage = node.get("storageClass")
        if storage == "static" or (kind == "VarDecl" and scope == "block" and storage != "extern"):
            return
        defined = kind == "FunctionDecl" and any(c.get("kind") == "CompoundStmt" for c in node.get("inner", ()))
        if kind == "VarDecl" and scope == "file" and storage != "extern":
            defined = True
        decls.append(dict(name=node["name"], kind="function" if kind == "FunctionDecl" else "data",
                          type=qt(node), defined=defined, implicit=bool(node.get("isImplicit")),
                          file=state["file"]))

    def walk(node, own, scope):
        note(node)
        kind = node.get("kind")
        if kind == "TypedefDecl" and node.get("name"):
            under = (node.get("type") or {}).get("qualType", "")
            if not re.match(r"(?:struct|union|enum) ", under) or "(unnamed" in under or "(anonymous" in under:
                typedefs[node["name"]] = under if not re.match(r"(?:struct|union) \(", under) else None
            else:
                typedefs[node["name"]] = under
        if kind in ("FunctionDecl", "VarDecl") and scope == "block":
            declare(node, scope)
        if own:
            t = (node.get("type") or {}).get("qualType", "")
            if kind == "MemberExpr" and node.get("inner"):
                r = record_of((node["inner"][0].get("type") or {}).get("qualType", ""))
                if r:
                    members[(r, node.get("name", ""))] += 1
            elif kind == "ArraySubscriptExpr":
                r = record_of(t) if t and "*" not in t else None
                if r:
                    sizes[r] += 1
            elif kind == "UnaryExprOrTypeTraitExpr":
                r = record_of((node.get("argType") or {}).get("qualType", "")) or (
                    record_of((node["inner"][0].get("type") or {}).get("qualType", ""))
                    if node.get("inner") else None)
                if r:
                    sizes[r] += 1
            elif kind == "OffsetOfExpr":
                sizes["<offsetof>"] += 1
            elif kind == "BinaryOperator" and node.get("opcode") in ("+", "-", "+=", "-=") and t.endswith("*"):
                r = record_of(t)
                if r:
                    sizes[r] += 1
            elif kind == "UnaryOperator" and node.get("opcode") in ("++", "--") and t.endswith("*"):
                r = record_of(t)
                if r:
                    sizes[r] += 1
            elif kind == "BinaryOperator" and node.get("opcode") == "=" and record_of(t) and "*" not in t:
                sizes[record_of(t)] += 1
        for child in node.get("inner", ()):
            walk(child, own, "block" if kind in ("FunctionDecl", "CompoundStmt") or scope == "block" else scope)

    for top in tree.get("inner", ()):
        note(top)
        declare(top, "file")
        own = top.get("kind") == "FunctionDecl" and state["file"] == target and \
            any(c.get("kind") == "CompoundStmt" for c in top.get("inner", ()))
        walk(top, own, "file")
    for d in decls:
        d["type"] = resolve_typedefs(d["type"], typedefs)
    return dict(members=[[r, f, n] for (r, f), n in sorted(members.items())],
                sizes=dict(sorted(sizes.items())), decls=decls)


IDENT = re.compile(r"(?<!struct )(?<!union )(?<!enum )\b[A-Za-z_]\w*\b")
KEYWORDS = {"struct", "union", "enum", "const", "volatile", "signed", "unsigned", "char", "short", "int", "long",
            "float", "double", "void", "_Bool", "restrict"}


def resolve_typedefs(t, typedefs, depth=6):
    """Replace typedef names by their underlying types. A typedef of an anonymous record
    stays a record named after the typedef (the layout probe's naming)."""
    for _ in range(depth):
        def sub(m):
            name = m[0]
            if name in KEYWORDS or name not in typedefs:
                return name
            under = typedefs[name]
            return f"struct {name}" if under is None else under
        prev, t = t, IDENT.sub(sub, t)
        if t == prev:
            break
    return re.sub(r"\s+", " ", t).strip()


def member_layout(layout, uses):
    """Units whose own code depends on a layout difference, at member granularity, per width.

    offset: reads a member whose offset differs from the Clang o32 target.
    size: sizeof, indexing, pointer arithmetic or copy of a record whose size differs.
    unknown: a member the layout table does not list (nested or anonymous); counted as a hazard.
    record: Delta VIII's flag, any such use of a record whose layout differs anywhere.
    """
    types = {}
    for key, t in layout["types"].items():
        if "@" not in key:
            types[t["name"]] = t
    out = {}
    for bits in WIDTHS:
        abi = f"m{bits}"
        diverging = {n for n, t in types.items() if t.get(f"{abi}_first_difference") not in (None, "<alignment>")}
        per_unit, field_units = {}, defaultdict(set)
        for rel, u in uses.items():
            if u is None:
                continue
            record_flag, offset, size, unknown = set(), set(), set(), set()
            for r, f, _ in u["members"]:
                if r not in diverging:
                    continue
                record_flag.add(r)
                t = types[r]
                if f not in t["members"]:
                    unknown.add(f"{r}.{f}")
                    continue
                i = t["members"].index(f)
                if t[abi]["offsets"][i] != t["target_clang"]["offsets"][i]:
                    offset.add(f"{r}.{f}")
                    field_units[f"{r}.{f}"].add(rel)
            for r in u["sizes"]:
                if r in diverging:
                    record_flag.add(r)
                    if types[r][abi]["size"] != types[r]["target_clang"]["size"]:
                        size.add(r)
            per_unit[rel] = dict(record=sorted(record_flag), offset=sorted(offset), size=sorted(size),
                                 unknown=sorted(unknown))
        flagged = [u for u, d in per_unit.items() if d["record"]]
        member = [u for u, d in per_unit.items() if d["offset"] or d["size"] or d["unknown"]]
        shifts = {}
        for n in diverging:
            t = types[n]
            moved = [m for i, m in enumerate(t["members"]) if t[abi]["offsets"][i] != t["target_clang"]["offsets"][i]]
            if moved:
                shifts[n] = dict(first_moved=moved[0], moved=len(moved), members=len(t["members"]),
                                 pointer_members=t["pointer_members"][:8])
        out[str(bits)] = dict(record_level_units=len(flagged), member_level_units=len(member),
                              artifact_units=len(set(flagged) - set(member)),
                              offset_units=sum(bool(d["offset"]) for d in per_unit.values()),
                              size_units=sum(bool(d["size"]) for d in per_unit.values()),
                              unknown_units=sum(bool(d["unknown"]) for d in per_unit.values()),
                              top_fields=[dict(field=f, units=len(us)) for f, us in
                                          sorted(field_units.items(), key=lambda x: (-len(x[1]), x[0]))[:15]],
                              shifts=dict(sorted(shifts.items(), key=lambda x: -x[1]["moved"])[:12]),
                              units=per_unit)
    return out


# Declaration agreement ------------------------------------------------------

def split_function(t):
    """'int (short, void *)' -> ('int', ['short', 'void *']) or None for a non-function type."""
    t = t.strip()
    if not t.endswith(")"):
        return None
    depth = 0
    for i in range(len(t) - 1, -1, -1):
        depth += t[i] == ")"
        depth -= t[i] == "("
        if depth == 0:
            ret, params = t[:i].strip(), t[i + 1:-1]
            if not ret or ret.endswith("(") or ret.endswith(")"):
                return None
            out, depth2, cur = [], 0, ""
            for ch in params:
                if ch == "," and depth2 == 0:
                    out.append(cur.strip())
                    cur = ""
                    continue
                depth2 += ch in "(["
                depth2 -= ch in ")]"
                cur += ch
            if cur.strip():
                out.append(cur.strip())
            return ret, out
    return None


INT_NAMES = {"char": 1, "short": 2, "int": 4, "long": None, "long long": 8, "_Bool": 1}


def scalar(t, bits, layout_sizes):
    """(class, size) of a type at a host width: int, float, pointer, record, void or unknown."""
    t = re.sub(r"\b(const|volatile|restrict|__restrict)\b", "", t)
    t = re.sub(r"\s+", " ", t).strip()
    if t.endswith("*") or "(*" in t:
        return ("pointer", bits // 8)
    m = re.fullmatch(r"(.+?) ?\[(\d*)\]", t)
    if m:
        k, s = scalar(m[1], bits, layout_sizes)
        return ("array:" + k, s * int(m[2]) if s is not None and m[2] else None)
    if t.startswith("enum "):
        return ("int", 4)
    m = re.fullmatch(r"(?:struct|union) (\w+)", t)
    if m:
        return ("record:" + m[1], layout_sizes.get((m[1], bits)))
    if t in ("float", "double", "long double"):
        return ("float", {"float": 4, "double": 8}.get(t, 16))
    if t == "void":
        return ("void", 0)
    words = [w for w in t.split() if w not in ("signed", "unsigned")]
    if "int" in words and len(words) > 1:
        words.remove("int")
    base = " ".join(words) or "int"
    if base in INT_NAMES:
        size = INT_NAMES[base]
        return ("int", size if size is not None else bits // 8)
    return ("unknown:" + t, None)


VERDICTS = ("same-abi", "unprototyped", "ignored-return", "narrow-return", "pointer-int", "reinterpret", "arity",
            "width", "class")
HAZARD_VERDICTS = ("narrow-return", "pointer-int", "reinterpret", "arity", "width", "class")


def worse(a, b):
    return a if VERDICTS.index(a) >= VERDICTS.index(b) else b


def kind_of(c):
    return c[0].split(":")[0]


def value_difference(x, y, bits, layout_sizes, role):
    """How a value of type x (one side) and type y (the other) differ at one width."""
    cx, cy = scalar(x, bits, layout_sizes), scalar(y, bits, layout_sizes)
    kx, ky = kind_of(cx), kind_of(cy)
    if cx == cy or (kx == ky and cx[1] == cy[1] and cx[1] is not None and kx != "unknown"):
        return "same-abi"
    if kx == ky == "int":
        if role == "param" and max(cx[1], cy[1]) <= 4:
            return "same-abi"       # promoted to int by the caller on o32 and on x86
        if role == "return" and cy[1] < 4 <= cx[1]:
            return "narrow-return"  # x is the caller's view; the callee leaves upper bits unspecified on x86
        if role == "return" and cx[1] < cy[1]:
            return "same-abi"       # the caller truncates, as on the target
        return "width"
    if {kx, ky} <= {"pointer", "int"}:
        return "same-abi" if cx[1] == cy[1] else "pointer-int"
    if "float" in (kx, ky) or "void" in (kx, ky):
        return "class"
    if kx in ("array", "record") or ky in ("array", "record"):
        return "reinterpret" if role == "data" else "width"
    return "width" if cx[1] != cy[1] else "class"


def call_difference(caller, callee, bits, layout_sizes):
    """A call through the caller's declaration of a function defined with the callee's type.

    same-abi       every position agrees in class and size after promotion.
    unprototyped   the caller's declaration is K&R "()": arguments are promoted, the definition decides.
    ignored-return the caller declares void and discards whatever the callee returns.
    narrow-return  the callee returns an integer narrower than int that the caller reads as int:
                   o32 callers see the callee's extension, x86 leaves the upper bits unspecified.
    pointer-int    a pointer on one side and an integer on the other, of different size at this width.
    arity          the two sides disagree on the number of parameters.
    class          integer against floating point, or a value read from a void function.
    width          any other size difference.
    """
    fa, fb = split_function(caller), split_function(callee)
    if fa is None or fb is None:
        return "class"
    (ra, pa), (rb, pb) = fa, fb
    verdict = "same-abi"
    if ra == "void":
        verdict = "ignored-return" if rb != "void" else verdict
    elif rb == "void":
        verdict = "class"
    else:
        verdict = worse(verdict, value_difference(ra, rb, bits, layout_sizes, "return"))
    if not pa or not pb:
        if pa != pb and pa not in ([], ["void"]) and pb not in ([], ["void"]):
            verdict = worse(verdict, "unprototyped")
        elif pa != pb:
            verdict = worse(verdict, "unprototyped")
        return verdict
    if len(pa) != len(pb) and "..." not in pa and "..." not in pb:
        return worse(verdict, "arity")
    for x, y in zip(pa, pb):
        if "..." in (x, y):
            break
        verdict = worse(verdict, value_difference(x, y, bits, layout_sizes, "param"))
    return verdict


def declaration_agreement(uses, layout):
    """Names declared with more than one type across units, classified per width.

    A function with one C definition is judged call by call: each other declaration
    against the definition. Without a definition (unrecovered or SDK code) every pair
    of declarations is compared. Data declarations are compared pairwise: a different
    element type over the same storage is a byte-order hazard on a little-endian host.
    """
    layout_sizes = {}
    for key, t in layout["types"].items():
        if "@" in key:
            continue
        for bits in WIDTHS:
            layout_sizes[(t["name"], bits)] = t[f"m{bits}"]["size"]
    seen = defaultdict(lambda: defaultdict(lambda: dict(files=set(), defined=False, kind=None)))
    for rel, u in uses.items():
        if not u:
            continue
        for d in u["decls"]:
            if d["implicit"]:
                continue
            e = seen[d["name"]][d["type"]]
            e["files"].add(d["file"] or rel)
            e["defined"] |= d["defined"]
            e["kind"] = d["kind"]
    out = []
    for name, types in sorted(seen.items()):
        if len(types) < 2:
            continue
        ts = sorted(types)
        kinds = {types[t]["kind"] for t in ts}
        defs = [t for t in ts if types[t]["defined"]]
        verdict = {}
        for bits in WIDTHS:
            worst = "same-abi"
            if len(kinds) > 1:
                worst = "class"
            elif kinds == {"function"} and len(defs) == 1:
                for t in ts:
                    if t != defs[0]:
                        worst = worse(worst, call_difference(t, defs[0], bits, layout_sizes))
            else:
                role = "data" if kinds == {"data"} else "pair"
                for i in range(len(ts)):
                    for j in range(i + 1, len(ts)):
                        if role == "data":
                            d = value_difference(ts[i], ts[j], bits, layout_sizes, "data")
                        else:
                            d = worse(call_difference(ts[i], ts[j], bits, layout_sizes),
                                      call_difference(ts[j], ts[i], bits, layout_sizes))
                        worst = worse(worst, d)
            verdict[str(bits)] = worst
        out.append(dict(symbol=name, kind=sorted(kinds)[0] if len(kinds) == 1 else "mixed",
                        defined=len(defs) == 1, types=ts,
                        files=sorted({f for t in ts for f in types[t]["files"]})[:6], verdict=verdict))
    return out


def lto_all(cc, bits, tree, rels, flags, work):
    """GCC LTO over every compiled unit, references left unresolved: mismatched symbol names."""
    lto = work / f"ltoall{bits}"
    lto.mkdir(exist_ok=True)

    def one(rel):
        obj = lto / (Path(rel).stem + ".o")
        cmd = [cc, f"-m{bits}", "-std=gnu99", "-ffreestanding", "-nostdinc", "-fcommon", "-fgnu89-inline",
               "-fno-pic", "-fno-pie", "-O0", "-flto", "-w", *flags, f"-I{tree / 'src/n64/include'}",
               f"-I{tree / 'src'}", "-c", str(tree / rel), "-o", str(obj)]
        return obj if subprocess.run(cmd, capture_output=True).returncode == 0 else None
    with ThreadPoolExecutor(os.cpu_count() or 2) as pool:
        objs = [o for o in pool.map(one, sorted(rels)) if o]
    rsp = work / f"ltoall{bits}.rsp"
    rsp.write_text("\n".join(map(str, objs)) + "\n")
    cmd = [cc, f"-m{bits}", "-nostdlib", "-static", "-no-pie", "-flto", "-O0", "-Wl,-e,0",
           "-Wl,--unresolved-symbols=ignore-all", "-Wl,--no-warn-rwx-segments", "-Wl,--allow-multiple-definition",
           "-Wlto-type-mismatch", "-fdiagnostics-plain-output", f"@{rsp}", "-o", str(work / f"ltoall{bits}.out")]
    p = subprocess.run(cmd, capture_output=True, text=True)
    names = set()
    for line in p.stderr.splitlines():
        if "[-Wlto-type-mismatch]" in line and "warning:" in line:
            found = re.findall(r"[\u2018']([^\u2019']+)[\u2019']", line)
            if found:
                names.add(found[0])
    return dict(objects=len(objs), linked=p.returncode == 0, symbols=sorted(names))


# ---------------------------------------------------------------------------
# Full-tree link proof


def full_link(cc, bits, objs, placeholders, aliases, lib, work):
    """Every object in one --no-undefined link; non-C references bound by class to placeholders."""
    rsp = work / f"full{bits}.rsp"
    bound = sorted(placeholders)
    rsp.write_text("\n".join([*map(str, objs), *(f"-Wl,--defsym={s}=0x1000" for s in bound),
                              *(f"-Wl,--defsym={a}={t}" for a, t in sorted(aliases.items())),
                              *(["-lgcc"] if lib else [])]) + "\n")
    cmd = [cc, f"-m{bits}", "-nostdlib", "-static", "-no-pie", "-Wl,-e,0", "-Wl,--no-undefined",
           "-Wl,--no-warn-rwx-segments", f"@{rsp}", "-o", str(work / f"full{bits}")]
    p = subprocess.run(cmd, capture_output=True, text=True)
    return dict(ok=p.returncode == 0, objects=len(objs), placeholders=len(bound),
                errors=p.stderr.strip().splitlines()[:12])


# ---------------------------------------------------------------------------
# Measurement


def frontier_sizes(root, canon):
    sizes = {}
    path = root / "config/frontier_task5.tsv"
    if path.is_file():
        for r in nr.rows(path):
            sizes[f"{r['scope']}:{int(r['entry'], 16):08X}"] = int(r["bytes"])
    return sizes


def measure(root=Path("."), cc="gcc", jobs=None, layouts=True, link=True, compat_keys=None, compat_groups=None):
    """compat_keys: optional platform keys a host layer implements (Delta X); adds a "compat" scenario.
    compat_groups: optional {name: keys} of further services, each measured on top of the layer, or a
    function of the width's platform_left giving that mapping (Delta XI: one measurement, not two)."""
    root = Path(root).resolve()
    jobs = jobs or os.cpu_count() or 2
    units = nr.inventory(root)
    targets = nr.target_symbols(root)
    identities = platform_identity.load(IDENTITIES)
    canon = canonical_providers(root, targets, identities)
    strict = portability.strict_flags(cc)
    relaxed = nr.relaxed_flags(cc)
    flags2 = v2_flags(strict)
    version = subprocess.check_output([cc, "--version"], text=True).splitlines()[0]
    clang = shutil.which("clang")
    clang_version = subprocess.check_output([clang, "--version"], text=True).splitlines()[0] if clang else None
    result = dict(schema=SCHEMA, method=METHOD, compiler=version, clang=clang_version, units=len(units),
                  exact_functions=sum(len(u["functions"]) for u in units.values()),
                  exact_bytes=sum(u["bytes"] for u in units.values()), widths={})
    sizes = frontier_sizes(root, canon)

    # Labels per canonical key: several names for one address are one provider.
    labels = defaultdict(set)
    for label, p in canon.items():
        if p["cls"] != "target-data":
            labels[p["key"]].add(label)
    result["providers"] = {k: dict(labels=sorted(v), cls=canon[sorted(v)[0]]["cls"],
                                   name=canon[sorted(v)[0]]["name"], kind=canon[sorted(v)[0]]["kind"],
                                   size=sizes.get(k))
                           for k, v in sorted(labels.items())}

    layout = nr.record_layouts(root, cc) if layouts and clang else None
    uses = {}
    if layout and clang:
        records = {t["name"] for t in layout["types"].values()}
        with ThreadPoolExecutor(jobs) as pool:
            for rel, u in zip(units, pool.map(lambda r: ast_pass(clang, root, Path(r), records), units)):
                uses[rel] = u

    with tempfile.TemporaryDirectory() as temp:
        work = Path(temp)
        tree1, tree2 = work / "profile1", work / "profile2"
        nr.mirror(root, tree1)
        nr.mirror(root, tree2)
        prototypes = {}
        for bits in WIDTHS:
            wres = {}
            # Host profile v1, as Delta VIII measures it.
            def v1(rel):
                # Delta XI: the symbol table and the relaxed retry are read in the worker,
                # not one unit at a time afterwards. Same objects, same order of results.
                obj = work / f"h1_{bits}" / (Path(rel).stem + ".o")
                ok, errs, _ = nr.compile_unit(cc, bits, tree1, rel, obj, strict)
                if ok:
                    return rel, ok, errs, nr.symbols(obj), False
                if errs == ["c-strictness"]:
                    o = work / f"rx_{bits}" / (Path(rel).stem + ".o")
                    if nr.compile_unit(cc, bits, tree1, rel, o, relaxed)[0]:
                        return rel, ok, errs, nr.symbols(o), True
                return rel, ok, errs, None, False
            with ThreadPoolExecutor(jobs) as pool:
                first = list(pool.map(v1, units))
            objects1, pending1, failed1 = {}, set(), {}
            for rel, ok, errs, syms, relaxed_ok in first:
                if ok:
                    objects1[rel] = syms
                elif relaxed_ok:
                    objects1[rel] = syms
                    pending1.add(rel)
                else:
                    failed1[rel] = errs
            definer = {}
            for rel, (defined, _) in objects1.items():
                for s in defined:
                    definer.setdefault(s, rel)

            # Host profile v2: prototypes for the implicit declarations of the C99 units.
            v2 = {}
            for rel in sorted(pending1):
                ok, errs, haz, implicit = compile_v2(cc, bits, tree2, rel, work / "probe" / f"{bits}.o", flags2)
                protos, missing = [], []
                for name in implicit:
                    d = definer.get(name)
                    proto = prototype(cc, tree2, d, name, work) if d else None
                    if proto:
                        protos.append(proto)
                    else:
                        missing.append(name)
                if protos and rel not in prototypes:
                    apply_prototypes(tree2, rel, protos)
                    prototypes[rel] = dict(prototypes=protos, missing=missing,
                                           pointer_returns=[p for p in protos if RETURN_POINTER.search(p)])
                ok, errs, haz, implicit = compile_v2(cc, bits, tree2, rel, work / f"h2_{bits}" /
                                                     (Path(rel).stem + ".o"), flags2)
                v2[rel] = dict(ok=ok, errors=errs, hazards=haz, implicit=implicit)

            # Section graphs. Profile v2 differs from v1 only in the C99 units, so the
            # other units' v1 objects serve both.
            def sectioned(args):
                rel, tree, flags, tag = args
                obj = work / f"sec{tag}_{bits}" / (Path(rel).stem + ".o")
                if tag == "2":
                    ok = compile_v2(cc, bits, tree, rel, obj, flags, nr.SECTION_FLAGS)[0]
                else:
                    ok = nr.compile_unit(cc, bits, tree, rel, obj, flags, nr.SECTION_FLAGS)[0]
                return rel, tag, (nr.section_graph(obj) if ok else None), obj
            jobs_list = [(r, tree1, relaxed if r in pending1 else strict, "1") for r in objects1]
            jobs_list += [(r, tree2, flags2, "2") for r, v in v2.items() if v["ok"]]
            with ThreadPoolExecutor(jobs) as pool:
                done = list(pool.map(sectioned, jobs_list))
            graphs = {"1": {}, "2": {}}
            objs2 = []
            for rel, tag, g, obj in done:
                if g is None:
                    continue
                graphs[tag][rel] = g
                if tag == "2" or rel not in pending1:
                    objs2.append(obj)
            graphs["2"] = {**{r: g for r, g in graphs["1"].items() if r not in pending1}, **graphs["2"]}
            aliases = {a: t["target"] for a, t in targets.items() if t["kind"] == "c-alias"}
            for tag in graphs:
                defined = set().union(*(d for _, d, _ in graphs[tag].values()))
                for rel, (f_, d_, e_) in list(graphs[tag].items()):
                    e2 = {sec: {(k, aliases[r] if k == "sym" and r in aliases and aliases[r] in defined else r)
                                for k, r in refs} for sec, refs in e_.items()}
                    graphs[tag][rel] = (f_, d_, e2)
            uncompiled1 = {f: rel for rel in failed1 for f in units[rel]["functions"]}
            failed2 = {r for r in units if r not in graphs["2"]}
            uncompiled2 = {f: rel for rel in failed2 for f in units[rel]["functions"]}

            hard1, deps1, exact1, _ = section_nodes(units, graphs["1"], pending1, uncompiled1, canon)
            hard2, deps2, exact2, data2 = section_nodes(units, graphs["2"], set(), uncompiled2, canon)
            needs2, comps2 = reach_needs(hard2, deps2)
            core2 = function_core(comps2, exact2, needs2, deps2)
            needs1, comps1 = reach_needs(hard1, deps1)
            core1 = function_core(comps1, exact1, needs1, deps1)
            ceiling = (PLATFORM, RUNTIME)
            ranked, every = rank_reverse(hard2, deps2, exact2, needs2, sizes, ceiling)
            manifest = {k for h in hard2.values() for c, k in h if c == PLATFORM and k.split(":")[0] in ("sdk", "context")}
            manifest_only = dict(scenario="manifest libultra and context only (Delta VIII's platform layer)",
                                 **tally(closed_nodes(hard2, deps2, (), manifest), exact2))
            core_keys = set(core2["needs"].get(REVERSE, []))
            joint = dict(scenario="portability ceiling and the core's reverse engineering",
                         keys=sorted(core_keys), **tally(closed_nodes(hard2, deps2, ceiling, core_keys), exact2))

            # Unit level, Delta VIII's method on the v1 objects, needs reclassified by canonical key.
            objs_u, _, _ = nr.resolve_aliases(objects1, targets)
            providers = nr.link_graph(units, objs_u, targets)
            closed_u, refs_u, deps_u, reach_u, _, hard_u = nr.closure(units, objs_u, providers,
                                                                      set(uncompiled1), targets, pending1)
            core_u = nr.core_cycle(units, deps_u, hard_u, refs_u)
            reclass = defaultdict(set)
            labels_core = 0
            for kind, names in core_u["needs"].items():
                for s in names:
                    labels_core += 1
                    if kind == "c-uncompiled":
                        cls = C99 if s in pending1 and v2.get(s, {}).get("ok") else UNCOMPILED
                        reclass[cls].add(s)
                    else:
                        p = canon.get(s)
                        reclass[p["cls"] if p else UNRESOLVED].add(p["key"] if p else s)
            distinct_core = sum(len(v) for v in reclass.values())

            # Full-tree link of host profile v2 objects, every non-C reference to a placeholder.
            full = None
            lib = nr.libgcc(cc, bits)[0]
            if link and objs2:
                undefined, defined = set(), set()
                with ThreadPoolExecutor(jobs) as pool:
                    tables = list(pool.map(nr.symbols, objs2))
                for d, u in tables:
                    defined |= d
                    undefined |= u
                alias_bind = {a: t for a, t in aliases.items() if a in undefined and t in defined and a not in defined}
                rest = undefined - defined - set(alias_bind)
                by_class = defaultdict(set)
                bind = set()
                for sym in rest:
                    cls, key = classify(sym, {}, set(), {}, canon)
                    if cls == "host-runtime" and lib and sym not in nr.HOST_RUNTIME:
                        continue
                    by_class[cls].add(sym if cls in ("target-data", "host-runtime", UNRESOLVED) else key)
                    bind.add(sym)
                full = full_link(cc, bits, objs2, bind, alias_bind, lib, work)
                full["placeholders_by_class"] = {k: len(v) for k, v in sorted(by_class.items())}
                full["providers_by_class"] = {k: sorted(v) for k, v in sorted(by_class.items()) if k != "target-data"}
            lto = lto_all(cc, bits, tree2, [r for r in graphs["2"]], flags2, work) if link else None

            if compat_keys is not None:
                keys = set(compat_keys)
                platform_left = sorted({k for h in hard2.values() for c, k in h if c in (PLATFORM, RUNTIME)} - keys)
                groups = compat_groups(platform_left) if callable(compat_groups) else (compat_groups or {})
                wres["compat"] = dict(
                    keys=len(keys), **tally(closed_nodes(hard2, deps2, (), keys), exact2),
                    with_reverse=tally(closed_nodes(hard2, deps2, (), keys | core_keys), exact2),
                    core_platform_left=sorted(set(core2["needs"].get(PLATFORM, [])) - keys),
                    core_runtime_left=sorted(set(core2["needs"].get(RUNTIME, [])) - keys),
                    platform_left=platform_left,
                    groups={g: tally(closed_nodes(hard2, deps2, (), keys | set(more)), exact2)
                            for g, more in groups.items()})
            wres.update(
                compile=dict(v1=len(objects1) - len(pending1), v1_pending=sorted(pending1),
                             v2=len(graphs["2"]), failed_v2=sorted(failed2),
                             v2_units={r: v for r, v in sorted(v2.items())}),
                unit_core=dict(units=core_u["units"], functions=core_u["functions"], bytes=core_u["bytes"],
                               labels=labels_core, distinct=distinct_core,
                               reclassified={c: sorted(v) for c, v in sorted(reclass.items())},
                               counts={c: len(v) for c, v in sorted(reclass.items())}),
                function_core_v1=core1, function_core=core2,
                closed_v1=tally(closed_nodes(hard1, deps1), exact1),
                scenarios=scenarios(hard2, deps2, exact2), core_joint=joint, manifest_platform=manifest_only,
                reverse_ranked=ranked, reverse_all=every,
                full_link=full, lto=lto,
                components_over_1=sum(1 for c in comps2 if len(c) > 1))
            result["widths"][str(bits)] = wres
        result["prototypes"] = prototypes

    # Layout and declaration evidence counts only when Clang read every unit. A unit
    # whose AST failed would be silently missing from both aggregates.
    failed_ast = sorted(rel for rel in units if uses.get(rel) is None) if layout and clang else sorted(units)
    result["ast"] = dict(units=len(units), ok=len(units) - len(failed_ast), failed=failed_ast)
    complete = bool(layout and uses) and not failed_ast
    if layout and uses:
        result["layout"] = member_layout(layout, uses)
        result["declarations"] = declaration_agreement(uses, layout)
        for bits in WIDTHS:
            lto = result["widths"][str(bits)]["lto"]
            ast = {d["symbol"] for d in result["declarations"]}
            if lto:
                lto["also_in_ast"] = sorted(set(lto["symbols"]) & ast)
                lto["only_lto"] = sorted(set(lto["symbols"]) - ast)
    result["evidence"] = "measured" if complete else "partial" if layout and uses else "unavailable"
    result["links"] = "measured" if link else "not run"
    return result


# ---------------------------------------------------------------------------
# Ledger


COUNTS = ["units", "exact_functions", "exact_bytes",
          "compile_v1_64", "compile_v2_32", "compile_v2_64",
          "unit_core_units", "unit_core_functions", "unit_core_labels", "unit_core_distinct",
          "unit_core_reverse", "unit_core_platform", "unit_core_runtime", "unit_core_c99",
          "function_core_functions", "function_core_bytes", "function_core_reverse", "function_core_platform",
          "closed_v1_64", "closed_v2_64", "closed_platform_64", "closed_ceiling_32", "closed_ceiling_64",
          "closed_ceiling_bytes_64", "closed_all_64", "reverse_total", "reverse_total_bytes",
          "decl_disagreements", "decl_hazard_32", "decl_hazard_64",
          "layout_record_units_64", "layout_member_units_64", "full_link_32", "full_link_64"]
FIELDS = ["milestone", "pr", "revision", "method", "compiler", "clang", *COUNTS]


def history_row(result):
    """The ledger row for one complete measurement. Partial evidence never makes a row.

    Refused when Clang's AST failed for any unit (layout and declaration counts would
    silently omit it), when the links were not run (full_link would read as a failure),
    or when a full-tree or LTO link result is missing at either width.
    """
    ast = result.get("ast") or {}
    if result.get("evidence") != "measured" or ast.get("failed") or ast.get("ok") != result.get("units"):
        raise ValueError(f"layout and declaration evidence incomplete (AST {ast.get('ok')} of {result.get('units')} "
                         f"units): no ledger row")
    if result.get("links") != "measured" or any(not result["widths"][b].get("full_link") or
                                                 not result["widths"][b].get("lto") for b in ("32", "64")):
        raise ValueError("links not measured at both widths: no ledger row")
    w32, w64 = result["widths"]["32"], result["widths"]["64"]

    def sc(w, prefix):
        return next(s for s in w["scenarios"] if s["scenario"].startswith(prefix))
    uc = w64["unit_core"]["counts"]
    fc = w64["function_core"]["missing"]
    decls = result["declarations"]
    return dict(
        units=result["units"], exact_functions=result["exact_functions"], exact_bytes=result["exact_bytes"],
        compile_v1_64=w64["compile"]["v1"], compile_v2_32=w32["compile"]["v2"], compile_v2_64=w64["compile"]["v2"],
        unit_core_units=w64["unit_core"]["units"], unit_core_functions=w64["unit_core"]["functions"],
        unit_core_labels=w64["unit_core"]["labels"], unit_core_distinct=w64["unit_core"]["distinct"],
        unit_core_reverse=uc.get(REVERSE, 0), unit_core_platform=uc.get(PLATFORM, 0),
        unit_core_runtime=uc.get(RUNTIME, 0), unit_core_c99=uc.get(C99, 0),
        function_core_functions=w64["function_core"]["functions"], function_core_bytes=w64["function_core"]["bytes"],
        function_core_reverse=fc.get(REVERSE, 0), function_core_platform=fc.get(PLATFORM, 0),
        closed_v1_64=w64["closed_v1"]["functions"], closed_v2_64=sc(w64, "nothing")["functions"],
        closed_platform_64=sc(w64, "platform layer")["functions"],
        closed_ceiling_32=sc(w32, "platform layer and")["functions"],
        closed_ceiling_64=sc(w64, "platform layer and")["functions"],
        closed_ceiling_bytes_64=sc(w64, "platform layer and")["bytes"],
        closed_all_64=sc(w64, "everything")["functions"],
        reverse_total=len(w64["reverse_all"]),
        reverse_total_bytes=sum(r["size"] or 0 for r in w64["reverse_all"]),
        decl_disagreements=len(decls),
        decl_hazard_32=sum(d["verdict"]["32"] in HAZARD_VERDICTS for d in decls),
        decl_hazard_64=sum(d["verdict"]["64"] in HAZARD_VERDICTS for d in decls),
        layout_record_units_64=result["layout"]["64"]["record_level_units"],
        layout_member_units_64=result["layout"]["64"]["member_level_units"],
        full_link_32=int(w32["full_link"]["ok"]),
        full_link_64=int(w64["full_link"]["ok"]))


def read_history():
    if not HISTORY.is_file():
        return []
    with HISTORY.open(newline="") as f:
        return list(csv.DictReader(f, delimiter="\t"))


def record(specs, cc, jobs):
    """Measure merged trees in temporary worktrees and update the ledger. Nothing in them changes.

    The platform identities come from this checkout: they describe the ROM, not a tree.
    """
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


# ---------------------------------------------------------------------------
# Report


def report(result):
    out = [f"Dependency core {result['method']} · {result['compiler']} · {result['units']} units, "
           f"{result['exact_functions']} exact functions"]
    ast = result.get("ast") or {}
    out.append(f"Clang AST read for {ast.get('ok')} of {ast.get('units')} units; layout and declaration evidence "
               f"{result.get('evidence')}" + (f"; failed: {', '.join(ast['failed'][:8])}" if ast.get("failed") else "")
               + f"; links {result.get('links')}")
    for bits in ("32", "64"):
        w = result["widths"][bits]
        c = w["compile"]
        out.append(f"-m{bits}: host profile v1 {c['v1']} units (+{len(c['v1_pending'])} C99), v2 {c['v2']} units; "
                   f"still failing {len(c['failed_v2'])}")
        u = w["unit_core"]
        out.append(f"-m{bits}: unit core {u['units']} units {u['functions']} fns; {u['labels']} labels needed = "
                   f"{u['distinct']} distinct: " + ", ".join(f"{k} {v}" for k, v in u["counts"].items()))
        for name, fc in (("function core (v1)", w["function_core_v1"]), ("function core (v2)", w["function_core"])):
            out.append(f"-m{bits}: {name} {fc['functions']} fns {fc['bytes']} B in {fc['units']} units, "
                       f"{fc['dependents']} dependent fns; needs " +
                       ", ".join(f"{k} {v}" for k, v in fc["missing"].items()))
        out.append(f"-m{bits}: closed exact functions, Delta VIII method: {w['closed_v1']['functions']}")
        for s in w["scenarios"]:
            out.append(f"    {s['scenario']:58s} {s['functions']:5d} fns {s['bytes']:7d} B {s['units']:4d} units")
        mo = w["manifest_platform"]
        out.append(f"    {mo['scenario']:58s} {mo['functions']:5d} fns {mo['bytes']:7d} B {mo['units']:4d} units")
        j = w["core_joint"]
        out.append(f"    {j['scenario']:58s} {j['functions']:5d} fns {j['bytes']:7d} B {j['units']:4d} units")
        out.append(f"-m{bits}: reverse engineering beyond the ceiling (greedy, upper bounds):")
        for r in w["reverse_ranked"][:12]:
            name = result["providers"].get(r["key"], {}).get("labels", [r["key"]])
            out.append(f"    +{r['unlocks']:4d} fns {r['unlocked_bytes']:7d} B  {r['key']:24s} {r['size'] or '?':>5} B "
                       f"reached by {r['reached_by']:4d}, sole blocker of {r['sole_blocker_of']:3d}  {name[0]}")
        fl = w.get("full_link")
        if fl:
            out.append(f"-m{bits}: full-tree link {'ok' if fl['ok'] else 'FAILED'}: {fl['objects']} objects, "
                       f"placeholders {fl['placeholders_by_class']}")
        if w.get("lto"):
            out.append(f"-m{bits}: LTO over {w['lto']['objects']} units: {len(w['lto']['symbols'])} mismatched symbols"
                       f" ({len(w['lto'].get('also_in_ast', []))} also found by the AST)")
    if result.get("layout"):
        for bits in ("32", "64"):
            lay = result["layout"][bits]
            out.append(f"-m{bits}: layout use: record level {lay['record_level_units']} units, member level "
                       f"{lay['member_level_units']} (offset {lay['offset_units']}, size {lay['size_units']}, "
                       f"unknown member {lay['unknown_units']}); record-level only {lay['artifact_units']}")
        decls = result["declarations"]
        for bits in ("32", "64"):
            out.append(f"-m{bits}: declarations: {len(decls)} names disagree; " +
                       ", ".join(f"{k} {v}" for k, v in Counter(d['verdict'][bits] for d in decls).most_common()))
    return "\n".join(out)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--cc", default="gcc")
    ap.add_argument("-j", "--jobs", type=int, default=None)
    ap.add_argument("-o", "--output", default=str(OUT))
    ap.add_argument("--no-layouts", action="store_true", help="skip Clang layouts, member use and declarations")
    ap.add_argument("--no-link", action="store_true", help="skip the full-tree and LTO links")
    ap.add_argument("--row", action="store_true", help="print the ledger row as JSON")
    ap.add_argument("--at", action="append", metavar="LABEL:PR:SHA",
                    help="measure a merged tree in a temporary worktree and write its ledger row")
    args = ap.parse_args(argv)
    if args.row and (args.no_link or args.no_layouts):
        ap.error("--row needs the full measurement: drop --no-link and --no-layouts")
    if args.at:
        record(args.at, args.cc, args.jobs)
        return 0
    os.chdir(ROOT)
    result = measure(ROOT, args.cc, args.jobs, layouts=not args.no_layouts, link=not args.no_link)
    out = Path(args.output)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(result, indent=1, sort_keys=True, default=sorted) + "\n")
    print(report(result))
    if args.row:
        try:
            print(json.dumps(history_row(result), sort_keys=True))
        except ValueError as e:
            print(f"no ledger row: {e}", file=sys.stderr)
            return 1
    print(out)
    return 0


if __name__ == "__main__":
    sys.exit(main())
