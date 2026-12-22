"""Host profile v3: one call-compatible declaration per function, without changing what callers pass. Media-free.

Operation Delta X. Delta IX found 215 names declared with more than one type
across the recovered tree, 60 of them hazards at -m32 and 76 at -m64. Delta X
finds that WebAssembly, which types every call, turns 26 such C-to-C calls into
traps. GCC 2.7.2 compiled each caller against its own declaration, so a host that
wants the target's behavior cannot simply impose the definition's prototype on
every caller: a caller that declares a short parameter truncates the argument,
and the target callee sees the truncated value.

Host profile v3 rewrites a non-defining declaration, in a temporary copy of the
tree only, when the result passes exactly what the original passed and reads the
result exactly as the target does:

return type   taken from the definition (or from the compatibility layer for a
              platform routine). A caller that declared void discards the value
              as before. A callee returning u16 or s8 is read as u16 or s8 and then
              converted, which reproduces the o32 callee's extension that x86 leaves
              unspecified.
parameters    the caller's own list, which reproduces its conversions. A K&R "()"
              declaration takes the definition's list only when every parameter is
              already a promoted type, so promotion and conversion agree. A fixed
              list becomes the definition's variadic list when it matches the fixed
              part, since default promotions then pass the same values.

Everything else is left alone and reported with its reason: arity disagreements,
a value read from a void function or across integer and floating point, pointer
against integer at 64 bits (the address model's problem, not a declaration's),
records by value and declarations inside macros. Data symbols read with
different element types need per-access byte order and are not declarations
to fix. The production tree is never modified.

    python3 tools/host_declarations.py          # build/host-declarations.json
"""

import argparse
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor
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

import dependency_core as dc  # noqa: E402
import host_abi  # noqa: E402
import native_readiness as nr  # noqa: E402
import platform_identity  # noqa: E402
import portability  # noqa: E402

SCHEMA = 1
METHOD = "delta10-v1"
OUT = Path("build/host-declarations.json")
COMPAT_H = ROOT / "experiments/delta10/compat/compat.h"
AST_FLAGS = ["-target", "mips-unknown-linux-gnu", "-std=gnu99", "-ffreestanding", "-nostdinc", "-Isrc/n64/include",
             "-Isrc", "-fsyntax-only", "-w", "-Wno-error=implicit-function-declaration",
             "-Wno-error=int-conversion", "-Wno-error=incompatible-pointer-types"]
PROMOTED_INT = {"int", "unsigned int", "long", "unsigned long", "long long", "unsigned long long", "double"}
# compat.h type names in the target's builtin types.
COMPAT_TYPES = {"OSMesgQueue *": "void *", "OSMesg *": "void *", "OSMesg": "void *", "OSTime": "unsigned long long",
                "OSIntMask": "unsigned int", "OSEvent": "unsigned int", "uint32_t": "unsigned int", "int32_t": "int",
                "uint8_t": "unsigned char", "int8_t": "signed char", "uint16_t": "unsigned short",
                "uint64_t": "unsigned long long", "int64_t": "long long", "OSIoMesg *": "void *",
                "OSTimer *": "void *", "OSContPad *": "void *", "OSContStatus *": "void *"}


# ---------------------------------------------------------------------------
# Declarations with their source ranges


def declarations(clang, tree, rel):
    """Every external function and data declaration of one unit, with spelling file and offsets."""
    p = subprocess.run([clang, *AST_FLAGS, "-Xclang", "-ast-dump=json", str(rel)], cwd=tree,
                       capture_output=True, text=True)
    if p.returncode:
        return None
    state = {"file": None}
    out, typedefs = [], {}

    def track(loc):
        if not isinstance(loc, dict):
            return
        if "spellingLoc" in loc:
            track(loc["spellingLoc"])
            track(loc.get("expansionLoc"))
            return
        if "file" in loc:
            state["file"] = loc["file"]

    def visit(node, scope):
        track(node.get("loc"))
        rng = node.get("range") or {}
        file_at_begin = None
        track(rng.get("begin"))
        file_at_begin = state["file"]
        track(rng.get("end"))
        kind = node.get("kind")
        if kind == "TypedefDecl" and node.get("name"):
            under = (node.get("type") or {}).get("qualType", "")
            typedefs[node["name"]] = None if re.match(r"(?:struct|union) \(", under) else under
        if kind in ("FunctionDecl", "VarDecl") and node.get("name") and node.get("storageClass") != "static":
            body = any(c.get("kind") == "CompoundStmt" for c in node.get("inner", ()))
            is_extern_var = kind == "VarDecl" and (node.get("storageClass") == "extern" or scope == "file")
            if kind == "FunctionDecl" or is_extern_var:
                b, e = rng.get("begin", {}), rng.get("end", {})
                macro = "spellingLoc" in b or "spellingLoc" in e or "spellingLoc" in node.get("loc", {})
                t = node.get("type") or {}
                out.append(dict(name=node["name"], kind="function" if kind == "FunctionDecl" else "data",
                                raw=t.get("qualType", ""), canon=t.get("desugaredQualType") or t.get("qualType", ""),
                                defined=body or (kind == "VarDecl" and node.get("storageClass") != "extern"),
                                implicit=bool(node.get("isImplicit")), file=file_at_begin, macro=macro,
                                begin=b.get("offset"), end=(e.get("offset") or 0) + (e.get("tokLen") or 0),
                                variadic=bool(node.get("variadic")), scope=scope,
                                params=[(c.get("type") or {}).get("qualType", "") for c in node.get("inner", ())
                                        if c.get("kind") == "ParmVarDecl"]))
        for child in node.get("inner", ()):
            visit(child, "block" if kind in ("FunctionDecl", "CompoundStmt") or scope == "block" else scope)

    tree_json = json.loads(p.stdout)
    for top in tree_json.get("inner", ()):
        visit(top, "file")
    for d in out:   # the ABI view: every typedef resolved, as tools/dependency_core.py compares
        d["canon"] = dc.resolve_typedefs(d["canon"], typedefs)
    return out


# ---------------------------------------------------------------------------
# Canonical return types and call-compatible rewrites


def resolved(t, typedefs):
    return dc.resolve_typedefs(t, typedefs)


def compat_signatures():
    """{label: (return, [params], variadic)} for platform routines the compatibility layer binds."""
    protos = {}
    for m in re.finditer(r"^([A-Za-z_][\w ]*?\**)\s*\b(\w+)\((.*?)\);", COMPAT_H.read_text(), re.M):
        ret, name, args = m[1].strip(), m[2], m[3]
        params, variadic = [], False
        for a in [x.strip() for x in args.split(",")] if args.strip() not in ("", "void") else []:
            if a == "...":
                variadic = True
                continue
            a = re.sub(r"\b\w+$", "", a).strip() if not a.endswith("*") else a
            a = re.sub(r"\s*\*\s*\w+$", " *", a).strip() if re.search(r"\*\s*\w+$", a) else a
            params.append(COMPAT_TYPES.get(a, a))
        protos[name] = (COMPAT_TYPES.get(ret, ret), params, variadic)
    keys = host_abi.compat_services()
    targets = nr.target_symbols(ROOT)
    canon = dc.canonical_providers(ROOT, targets, platform_identity.load(dc.IDENTITIES))
    out = {}
    for label, p in canon.items():
        sym = keys.get(p["key"])
        if sym and sym in protos:
            out[label] = protos[sym]
    return out


def erase_pointer(t):
    t = t.strip()
    return "void *" if t.endswith("*") or "(*" in t else t


def declarator(name, ret, params, variadic):
    if ret.endswith("*") or ret.endswith("(*)"):
        head = f"{ret}{name}"
    else:
        head = f"{ret} {name}"
    plist = list(params) + (["..."] if variadic else [])
    return f"{head}({', '.join(plist) if plist else 'void'})"


def reconstruct(d):
    """A declaration from the AST's spelled type, or None where the syntax is not simple."""
    t = d["raw"]
    if d["kind"] == "function":
        f = dc.split_function(t)
        if not f or "(*" in f[0]:
            return None
        ret, params = f
        return f"{ret}{'' if ret.endswith('*') else ' '}{d['name']}({', '.join(params)})"
    if "(*)" in t:
        return t.replace("(*)", f"(*{d['name']})", 1)
    m = re.fullmatch(r"(.+?)\s*(\[.*\])", t)
    if m:
        return f"{m[1]} {d['name']}{m[2]}"
    if "(" in t:
        return None
    return f"{t}{'' if t.endswith('*') else ' '}{d['name']}"


def plan(decls, definitions, platform, typedefs_of):
    """Which declarations to rewrite, with the new declarator, and the reasons for the others."""
    rewrites, reasons = {}, defaultdict(Counter)
    for d in decls:
        if d["kind"] != "function" or d["defined"] or d["implicit"]:
            continue
        name = d["name"]
        if name in definitions:
            ret, params, variadic, _ = definitions[name]
        elif name in platform:
            ret, params, variadic = platform[name]
        else:
            continue
        mine = dc.split_function(d["canon"])
        if mine is None:
            reasons[name]["unparsed type"] += 1
            continue
        my_ret, my_params = mine
        my_variadic = "..." in my_params
        my_fixed = [p for p in my_params if p != "..."]
        if my_fixed == ["void"]:
            my_fixed = []
        if d["macro"] or d["begin"] is None:
            reasons[name]["declared in a macro"] += 1
            continue
        if ret.startswith(("struct ", "union ")) and not ret.endswith("*"):
            reasons[name]["record returned by value"] += 1
            continue
        # Return: the definition's, unless that changes the value's class.
        rk, mk = dc.scalar(ret, 32, {})[0].split(":")[0], dc.scalar(my_ret, 32, {})[0].split(":")[0]
        if my_ret != "void" and {rk, mk} != {"int"} and {rk, mk} != {"pointer"} and \
                {rk, mk} != {"int", "pointer"} and rk != mk:
            reasons[name]["return class differs (float, void or record)"] += 1
            continue
        if my_ret != "void" and ret == "void":
            reasons[name]["value read from a void function"] += 1
            continue
        if {rk, mk} == {"int", "pointer"}:
            reasons[name]["pointer against integer return"] += 1
            continue
        raw_split = dc.split_function(d["raw"])
        if rk == mk == "pointer" and raw_split:
            new_ret = raw_split[0]          # same width on every 32-bit host: keep the caller's spelling
        else:
            new_ret = erase_pointer(ret) if rk == "pointer" else ret
        # Parameters: the caller's own, so its conversions stay.
        raw = dc.split_function(d["raw"])
        raw_fixed = [p for p in (raw[1] if raw else []) if p != "..."]
        if raw_fixed == ["void"]:
            raw_fixed = []
        unprototyped = d["canon"].endswith("()") and not d["params"] and "(void)" not in d["raw"]
        if unprototyped:
            if any(p.startswith(("struct ", "union ")) and not p.endswith("*") for p in params):
                reasons[name]["record parameter"] += 1
                continue
            if not all(p in PROMOTED_INT or dc.scalar(p, 32, {})[0] == "pointer" for p in params):
                reasons[name]["K&R declaration of a definition with narrow parameters"] += 1
                continue
            new_params, new_variadic = [erase_pointer(p) for p in params], variadic
        else:
            if variadic and not my_variadic:
                if len(my_fixed) < len(params):
                    reasons[name]["arity differs"] += 1
                    continue
                new_params, new_variadic = raw_fixed[:len(params)], True
            elif len(my_fixed) != len(params) or variadic != my_variadic:
                reasons[name]["arity differs"] += 1
                continue
            else:
                new_params, new_variadic = raw_fixed, my_variadic
        new = declarator(name, new_ret, new_params, new_variadic)
        old = reconstruct(d)
        if old is not None and re.sub(r"\s+", "", old) == re.sub(r"\s+", "", new):
            continue
        rewrites[(d["file"], d["begin"], name)] = dict(name=name, end=d["end"], text=new)
    return rewrites, reasons


def apply(tree, decls_by_file, rewrites):
    """Rewrite each declaration statement that holds a planned declarator, keeping line numbers."""
    changed, skipped = Counter(), Counter()
    for path, decls in decls_by_file.items():
        groups = defaultdict(list)
        for d in decls:
            groups[d["begin"]].append(d)
        edits = []
        for begin, group in groups.items():
            group = sorted({(d["name"], d["end"]): d for d in group}.values(), key=lambda d: d["end"])
            plans = [rewrites.get((path, begin, d["name"])) for d in group]
            if not any(plans):
                continue
            pieces = [p["text"] if p else reconstruct(d) for d, p in zip(group, plans)]
            if any(x is None for x in pieces):
                skipped["statement too complex to rebuild"] += 1
                continue
            edits.append((begin, max(d["end"] for d in group), pieces, group))
        if not edits:
            continue
        file = tree / path
        text = file.read_bytes().decode("latin-1")
        for begin, end, pieces, group in sorted(edits, reverse=True):
            stmt_end = text.find(";", end)
            original = text[begin:stmt_end]
            if stmt_end < 0 or not all(d["name"] in original for d in group):
                skipped["source does not match the AST"] += 1
                continue
            prefix = "extern " if re.match(r"\s*extern\b", original) else ""
            body = "; ".join(prefix + x for x in pieces)
            text = text[:begin] + body + "\n" * original.count("\n") + text[stmt_end:]
            changed[path] += 1
        file.write_bytes(text.encode("latin-1"))
    return changed, skipped


# ---------------------------------------------------------------------------


def measure(root=Path("."), cc="gcc", jobs=None, link=True):
    root = Path(root).resolve()
    jobs = jobs or os.cpu_count() or 2
    clang = shutil.which("clang")
    if not clang:
        raise SystemExit("host_declarations.py needs Clang")
    units = nr.inventory(root)
    layout = nr.record_layouts(root, cc)
    records = {t["name"] for t in layout["types"].values()}
    strict = portability.strict_flags(cc)
    flags2 = dc.v2_flags(strict)
    result = dict(schema=SCHEMA, method=METHOD, units=len(units))
    with tempfile.TemporaryDirectory() as temp:
        work = Path(os.environ.get("DELTA10_KEEP") or temp)
        work.mkdir(parents=True, exist_ok=True)
        protos = host_abi.prototypes(root, cc, units, work, jobs)
        trees = {}
        for tag in ("v2", "v3"):
            tree = work / tag
            host_abi.mirror(root, tree, keep_layout=False)
            for rel, ps in protos.items():
                dc.apply_prototypes(tree, rel, ps)
            trees[tag] = tree
        with ThreadPoolExecutor(jobs) as pool:
            per_unit = dict(zip(units, pool.map(lambda r: declarations(clang, trees["v2"], r), units)))
        failed_ast = sorted(r for r, d in per_unit.items() if d is None)
        decls = [d for ds in per_unit.values() if ds for d in ds]
        # One definition per function: its type is canonical for the return.
        defs = defaultdict(list)
        for d in decls:
            if d["kind"] == "function" and d["defined"]:
                defs[d["name"]].append(d)
        definitions = {}
        for name, ds in defs.items():
            kinds = {x["canon"] for x in ds}
            if len(kinds) == 1:
                f = dc.split_function(ds[0]["canon"])
                if f:
                    params = [p for p in f[1] if p != "..."]
                    definitions[name] = (f[0], [] if params == ["void"] else params, "..." in f[1], ds[0]["file"])
        platform = compat_signatures()
        types_of = defaultdict(set)
        for d in decls:
            if d["kind"] == "function" and not d["implicit"]:
                types_of[d["name"]].add(d["canon"])
        disagreeing = {n for n, ts in types_of.items() if len(ts) > 1}
        candidates = [d for d in decls if d["name"] in disagreeing]
        rewrites, reasons = plan(candidates, definitions, platform, None)
        by_file = defaultdict(list)
        for d in decls:
            if d["file"] and not d["macro"] and d["begin"] is not None and not d["defined"]:
                by_file[d["file"]].append(d)
        seen_by_unit = {r: {d["name"] for d in ds} for r, ds in per_unit.items() if ds}

        def compile_all(tree, tag):
            def one(args):
                rel, bits = args
                obj = work / f"obj-{tag}-{bits}" / (Path(rel).stem + ".o")
                ok, errs, _, _ = dc.compile_v2(cc, bits, tree, rel, obj, flags2)
                return rel, bits, ok
            with ThreadPoolExecutor(jobs) as pool:
                return list(pool.map(one, [(r, b) for r in units for b in (32, 64)]))

        # A rewrite that a call site rejects (an argument count, a member of the result)
        # is withdrawn everywhere and the copy is rebuilt from profile v2.
        withdrawn = {}
        for attempt in range(6):
            shutil.rmtree(trees["v3"])
            shutil.copytree(trees["v2"], trees["v3"])
            active = {k: v for k, v in rewrites.items() if v["name"] not in withdrawn}
            changed, skipped = apply(trees["v3"], by_file, active)
            bad = sorted({rel for rel, bits, ok in compile_all(trees["v3"], "v3") if not ok})
            if not bad:
                break
            names = {v["name"] for v in active.values()}
            for rel in bad:
                p = subprocess.run([cc, "-m32", *nr.FLAGS, *flags2, "-fsyntax-only", "-fdiagnostics-plain-output",
                                    f"-I{trees['v3'] / 'src/n64/include'}", f"-I{trees['v3'] / 'src'}",
                                    str(trees["v3"] / rel)], capture_output=True, text=True)
                quoted = set(re.findall(r"[\u2018']([A-Za-z_]\w*)[\u2019']", p.stderr)) & names
                for n in (quoted or (seen_by_unit.get(rel, set()) & names)):
                    first = next((l.split("error: ", 1)[1] for l in p.stderr.splitlines() if "error: " in l), "error")
                    withdrawn.setdefault(n, dict(unit=rel, error=re.sub(r"[\u2018\u2019']", "", first)[:120]))
        else:
            raise RuntimeError("host profile v3 did not converge")
        reverted = sorted(withdrawn)
        compiled = {tag: Counter(b for _, b, ok in compile_all(trees[tag], tag) if ok) for tag in trees}

        # Re-measure the whole-tree agreement, LTO and the WebAssembly link on both trees.
        evidence = {}
        for tag, tree in trees.items():
            with ThreadPoolExecutor(jobs) as pool:
                uses = dict(zip(units, pool.map(lambda r: dc.ast_pass(clang, tree, Path(r), records), units)))
            agree = dc.declaration_agreement({r: u for r, u in uses.items() if u}, layout)
            hazards = {b: Counter(d["verdict"][b] for d in agree if d["verdict"][b] in dc.HAZARD_VERDICTS)
                       for b in ("32", "64")}
            evidence[tag] = dict(ast_failed=sum(u is None for u in uses.values()), disagreeing=len(agree),
                                 verdicts={b: dict(Counter(d["verdict"][b] for d in agree)) for b in ("32", "64")},
                                 hazards={b: sum(h.values()) for b, h in hazards.items()},
                                 hazard_symbols={b: sorted(d["symbol"] for d in agree
                                                           if d["verdict"][b] in dc.HAZARD_VERDICTS) for b in ("32", "64")})
            if link:
                (work / f"lto-{tag}").mkdir(exist_ok=True)
                lto = dc.lto_all(cc, 32, tree, list(units), flags2, work / f"lto-{tag}")
                evidence[tag]["lto_32"] = len(lto["symbols"])
                evidence[tag]["lto_32_symbols"] = lto["symbols"]
                evidence[tag]["lto_32_objects"] = lto["objects"]
                evidence[tag]["lto_32_linked"] = lto["linked"]
                evidence[tag]["wasm"] = wasm_signatures(tree, units, jobs, work / f"wasm-{tag}")
    result.update(ast_failed=failed_ast, definitions=len(definitions), platform_signatures=len(platform),
                  disagreeing_functions=len(disagreeing), planned=len(rewrites),
                  rewritten=sum(changed.values()), files_changed=len(changed), skipped=dict(skipped),
                  withdrawn=withdrawn, compiled={t: {str(b): n for b, n in c.items()} for t, c in compiled.items()},
                  left_alone=dict(sorted(Counter(r for rs in reasons.values() for r in rs).items())),
                  left_alone_symbols={r: sorted(n for n, rs in reasons.items() if r in rs)[:20]
                                      for r in sorted({r for rs in reasons.values() for r in rs})},
                  rewritten_symbols=sorted({r["name"] for r in rewrites.values()} - set(withdrawn)),
                  evidence=evidence)
    return result


def wasm_signatures(tree, units, jobs, work):
    """C-defined functions whose callers disagree with them at a WebAssembly link."""
    abi = host_abi.BY_NAME["wasm32"]
    work.mkdir(parents=True, exist_ok=True)

    def one(rel):
        obj = work / (Path(rel).stem + ".o")
        return obj if host_abi.compile_abi(abi, "gcc", tree, rel, obj, [])[0] else None
    with ThreadPoolExecutor(jobs) as pool:
        objs = [o for o in pool.map(one, units) if o]
    targets = nr.target_symbols(ROOT)
    canon = dc.canonical_providers(ROOT, targets, platform_identity.load(dc.IDENTITIES))
    aliases = {a: t["target"] for a, t in targets.items() if t["kind"] == "c-alias"}
    res = host_abi.link_abi(abi, "gcc", objs, canon, aliases, work)
    return dict(objects=len(objs), ok=res.get("ok"), c_signature_mismatches=res.get("signature_mismatches_c", []))


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--cc", default="gcc")
    ap.add_argument("--jobs", type=int)
    ap.add_argument("--no-link", action="store_true", help="skip LTO and the WebAssembly link")
    ap.add_argument("--out", type=Path, default=OUT)
    args = ap.parse_args(argv)
    r = measure(Path("."), args.cc, args.jobs, not args.no_link)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(r, indent=1, sort_keys=True) + "\n")
    print(f"{r['disagreeing_functions']} functions declared with more than one type; {r['planned']} declarations "
          f"planned, {r['rewritten']} rewritten in {r['files_changed']} files; withdrawn {len(r['withdrawn'])}")
    for tag, e in r["evidence"].items():
        w = e.get("wasm") or {}
        print(f"  {tag}: hazards -m32 {e['hazards']['32']}, -m64 {e['hazards']['64']}; LTO -m32 {e.get('lto_32')}; "
              f"WebAssembly C signature mismatches {len(w.get('c_signature_mismatches', []))}")
    print(f"  left alone: {r['left_alone']}")
    print(f"wrote {args.out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
