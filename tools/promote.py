"""Rewrite exact live drafts into the project vocabulary and re-verify them.

Each candidate comes from build/scale (make scale-live). The original words
are decompiled again by an external m2c checkout with the project's struct
views, symbol names and existing prototypes as context. The result must
compile with the maintained headers and link to the stock bytes at the stock
address. Boundary evidence is evaluated separately (see --evidence); this
tool never edits config/ or src/ unless --write is given, and then only for
candidates whose rewritten source is exact and whose boundary is accepted.

    python3 tools/promote.py ROM ../m2c [--write] [--only 8005AE80,...]
"""
import argparse
import csv
import json
import re
import struct
import subprocess
import sys
from collections import Counter, defaultdict
from multiprocessing import Pool
from pathlib import Path

from source_tree import destination, has_unit

sys.path.insert(0, str(Path(__file__).parent))
import extent
import rewrite
import native  # noqa: E402
from benchmark import recover  # noqa: E402
from layout import BASE, OUT, digest, layout, read_rom, rows  # noqa: E402

ROOT = OUT / "promote"
CODE_SIZE = {r.name: r.end - r.start for r in layout()[0] if r.role == "cpu"}
HEADERS = ("actors.h", "action_calls.h")
ACCEPTED = ("frame", "bounded", "pointer-return", "flanked-return", "called-return",
            "referenced-return", "closed-gap", "stored-entry")
BASIC = {"byte", "u16", "u32", "Process", "Actor", "Controller", "Bounds", "Pickup",
         "char", "short", "int", "long", "unsigned", "signed", "void", "struct"}


def ld_symbols(path):
    out = {}
    if path.exists():
        for name, value in re.findall(r"^\s*(\w+)\s*=\s*0x([0-9A-Fa-f]+);", path.read_text(), re.M):
            out.setdefault(int(value, 16), name)
    return out


def symbol_map(scope):
    """Address -> project label for one scope. Never invents names."""
    names = {}
    for r in native.records():
        if r["scope"] in ("global", scope):
            names[int(r["start"], 16)] = r["name"]
    for addr, name in ld_symbols(Path("config/symbols.ld")).items():
        names.setdefault(addr, name)
    if scope != "global":
        for addr, name in ld_symbols(Path("config") / (scope + ".ld")).items():
            names.setdefault(addr, name)
    return names


def preprocess(path):
    return subprocess.run(["cpp", "-P", "-undef", "-nostdinc", "-Isrc/n64/include", "-Isrc", str(path)],
                          check=True, capture_output=True, text=True).stdout


def vocabulary():
    """File-scope declarations from maintained units: name -> declaration.

    Definitions win over extern declarations; otherwise the most common
    spelling wins. Declarations that need a unit-local typedef are dropped.
    """
    from pycparser import c_ast, c_generator, c_parser

    gen = c_generator.CGenerator()
    seen = defaultdict(Counter)
    defined = {}
    header = preprocess(Path("src/n64/include/action_calls.h"))
    base = set(re.findall(r"\b(\w+)\s*(?:\(|;|,|\[)", header))
    for src in sorted(Path("src").rglob("*.c")):
        text = preprocess(src)
        try:
            ast = c_parser.CParser().parse(text, str(src))
        except Exception:
            continue
        local = set()
        for node in ast.ext:
            if isinstance(node, c_ast.Typedef):
                local.add(node.name)
        local -= {"byte", "u16", "u32", "Process", "Bounds", "Actor", "Controller", "Pickup"}
        for node in ast.ext:
            decl = node.decl if isinstance(node, c_ast.FuncDef) else node
            if not isinstance(decl, c_ast.Decl) or not decl.name:
                continue
            if isinstance(decl.type, (c_ast.Struct, c_ast.Union, c_ast.Enum)):
                continue
            d = c_ast.Decl(decl.name, [], [], ["extern"] if not isinstance(decl.type, c_ast.FuncDecl) else [],
                           [], decl.type, None, None)
            text_decl = gen.visit(d) + ";"
            if isinstance(decl.type, c_ast.FuncDecl) and not text_decl.startswith("extern"):
                text_decl = "extern " + text_decl
            used = set(re.findall(r"\b[A-Za-z_]\w*\b", text_decl))
            if used & local:
                continue
            if "static" in decl.storage:
                continue
            if isinstance(node, c_ast.FuncDef):
                defined[decl.name] = text_decl
            seen[decl.name][text_decl] += 1
    vocab = {name: c.most_common(1)[0][0] for name, c in seen.items()}
    vocab.update(defined)
    return vocab, base


def context_text(vocab, base, used):
    parts = [preprocess(Path("src/n64/include/action_calls.h"))]
    parts += [vocab[n] for n in sorted(used) if n in vocab and n not in base]
    return "\n".join(parts) + "\n"


def rename(asm, scope, names):
    """Replace m2c's placeholder labels with project labels where one exists."""
    symbolic, labels = recover(asm)
    new_data = {}

    def data(m):
        addr = int(m[1], 16)
        if addr in names:
            return names[addr]
        code = 0x80000450 <= addr < 0x80098270 or (
            scope != "global" and BASE <= addr < BASE + CODE_SIZE.get(scope, 0))
        label = ("func_" if code else "field_") + m[1]
        new_data[addr] = label
        return label

    def func(m):
        addr = int(m[1], 16)
        return names.get(addr, m[0])

    symbolic = re.sub(r"\bD_([0-9A-F]{8})\b", data, symbolic)
    symbolic = re.sub(r"\bfunc_([0-9A-F]{8})\b", func, symbolic)
    return symbolic, new_data


def clean(code, name, vocab, base):
    """Drop m2c's own prototypes when a maintained one exists; keep the rest."""
    lines, externs = [], []
    body_started = False
    for line in code.splitlines():
        if not body_started and re.match(r"^(?:\w[\w \*]*?)\b" + name + r"\(", line):
            body_started = True
        if body_started:
            lines.append(line)
            continue
        m = re.match(r"^(?:extern )?[^;()]*?\b(\w+)(?:\(.*\)|\[.*\])?;", line.split("/*")[0].strip())
        if m and (m[1] in vocab or m[1] in base):
            continue
        if line.strip() and not line.startswith("#") and not line.startswith("typedef"):
            externs.append(re.sub(r"\s*/\* extern \*/", "", line).rstrip())
    body = "\n".join(lines).strip() + "\n"
    used = set(re.findall(r"\b[A-Za-z_]\w*\b", body))
    decls = [vocab[n] for n in sorted(used) if n in vocab and n not in base and n != name]
    for e in externs:
        if not e.startswith("extern ") and "(" not in e:
            e = "extern " + e
        elif not e.startswith("extern "):
            e = "extern " + e
        decls.append(e)
    return decls, body


def m2c_run(m2c, asm, ctx, folder, flags=(), compiler="gcc"):
    folder.mkdir(parents=True, exist_ok=True)
    (folder / "input.s").write_text(asm)
    (folder / "ctx.c").write_text(ctx)
    r = subprocess.run([sys.executable, str(Path(m2c) / "m2c.py"), "-t", f"mips-{compiler}-c",
                        "--context", str(folder / "ctx.c"), "--globals", "used", *flags,
                        str(folder / "input.s")], capture_output=True, text=True, timeout=120)
    return r.returncode, r.stdout + ("\n/*" + r.stderr[-400:] + "*/" if r.returncode else "")


TYPES = {"s32": "int", "u8": "byte", "s16": "short", "s8": "signed char", "f32": "float",
         "f64": "double", "s64": "long long", "u64": "unsigned long long"}


def normalize(code):
    """Spell m2c's fixed-width names with the maintained typedefs."""
    code = re.sub(r"\b(s32|u8|s16|s8|f32|f64|s64|u64)\b", lambda m: TYPES[m[1]], code)
    code = re.sub(r"\n/\* Warning: [^\n]*\*/", "", code)
    return re.sub(r"^(\w[^\n;]*\))\s*\{$", r"\1\n{", code, flags=re.M)


RESTART = re.compile(
    r"^(?P<i> +)if \(\(u32\) \(g_current_controller->type - 2\) < 2U\) \{\n"
    r"(?P=i)    (?P<t>\w+) = saved_entry_count \* 4;\n"
    r"(?P=i)    saved_entry_count \+= 1;\n"
    r"(?P=i)    \((?P=t) \+ 0x801B0000\)->unk-1B80 = \(void \(\*\)\(\)\) g_current_controller->saved_entry;\n"
    r"(?P=i)\}\n"
    r"(?P=i)(?P<s>\w+) = &g_current_controller->pad18\[0x608\];\n"
    r"(?P=i)g_current_controller->saved_entry = (?P<f>\w+);\n"
    r"(?P=i)g_current_controller->sp = (?P=s);\n"
    r"(?P=i)g_current_controller->saved = (?P=s);\n"
    r"(?P=i)g_current_controller->entry = (?P=f);\n"
    r"(?P=i)func_8007CB84\(&g_current_controller->entry(?P<a>, (?P=f))?\);\n", re.M)


def restarts(body):
    """Fold m2c's expansion of the shared restart sequence into restart.h macros."""
    def sub(m):
        macro = "RESUME_WITH_TARGET" if m["a"] else "RESUME"
        return f"{m['i']}{macro}({m['f']});\n"
    new = RESTART.sub(sub, body)
    if new != body:
        for var in set(re.findall(r"^    \w[\w ]*?\*?(\w+);$", new, re.M)):
            if len(re.findall(r"\b" + var + r"\b", new)) == 1:
                new = re.sub(r"^    [^\n]*\b" + var + r";\n", "", new, flags=re.M)
    return new


def readable(body):
    """Give unique pointer temporaries plain role names. Purely cosmetic."""
    decls = re.findall(r"^    (Actor|Controller) \*((?:temp|var)_\w+);$", body, re.M)
    kinds = Counter(k for k, _ in decls)
    for kind, var in decls:
        new = {"Actor": "actor", "Controller": "controller"}[kind]
        if kinds[kind] == 1 and not re.search(r"\b" + new + r"\b", body):
            body = re.sub(r"\b" + var + r"\b", new, body)
    return body


def unknown_prototypes(decls, body):
    """Type m2c's unknown-return externs from their use. No names are invented."""
    out = []
    for d in decls:
        m = re.match(r"^(?:extern )?\? (\w+)\((.*)\);", d)
        if m:
            used = re.search(r"[=(,]\s*(?:\(\w+\)\s*)?" + m[1] + r"\(", body) or \
                re.search(r"\breturn " + m[1] + r"\(", body)
            args = m[2].replace("?", "int") or "void"
            d = f"extern {'int' if used else 'void'} {m[1]}({args});"
        m = re.match(r"^extern \? (\w+);", d)
        if m:
            d = (f"extern void {m[1]}(void);" if m[1].startswith("func_")
                 else f"extern int {m[1]};")
        if "?" in d:
            return None
        out.append(d)
    return out


def compose(decls, body, includes=("action_calls.h",), extra=""):
    head = "".join(f'#include "{h}"\n' for h in includes)
    uniq = list(dict.fromkeys(decls))
    return head + extra + "".join(d + "\n" for d in uniq) + "\n" + body


def check(job):
    """Compile one candidate in isolation and return its linked bytes."""
    name, start, scope, code, links, folder, compiler, flags = job
    native.OUT = folder
    native.run = lambda *a: subprocess.run(a, check=True, capture_output=True, timeout=60)
    (folder / "error.txt").unlink(missing_ok=True)
    path = folder / "trial.c"
    # IDO resolves quoted headers relative to the source, unlike compile_unit.
    if compiler == "ido":
        code = re.sub(r'^#include "(\w+\.h)"', lambda m: '#include "' + str(
            (Path("src/n64/include") / m[1]).resolve()) + '"', code, flags=re.M)
    path.write_text(code)
    try:
        body = path if compiler == "ido" else dict(native.compile_unit("trial", "-O2", path, native.FLAGS + flags))[name]
        rows_ = native.records()
        row = dict(name=name, start=f"{start:08X}", scope=scope)
        symbols = native.symbols_for(row, rows_) + links
        return native.link(name, body, start, symbols, "-O2")
    except Exception as e:  # compile or link failure
        (folder / "error.txt").write_text(str(e) + (getattr(e, "stderr", None) or b"").decode(errors="replace"))
        return None


def candidates(only=None):
    out = []
    for r in rows(OUT / "scale" / "live-all.tsv"):
        if r["best"] != "0":
            continue
        if not r["profile"].split()[0].endswith(("gcc2", "ido2")) or r["profile"].split()[1:] not in ([], ["-fno-cse-skip-blocks"]):
            continue
        if only and r["entry"] not in only:
            continue
        out.append(r)
    return out


def attempt(job):
    r, m2c, vocab, base, goal = job
    scope, entry = r["scope"], r["entry"]
    start = int(entry, 16)
    extra = r["profile"].split()[1:]
    compiler = "ido" if r["profile"].endswith("ido2") else "gcc"
    name = "func_" + entry
    folder = (ROOT / f"{scope}_{entry}").resolve()
    folder.mkdir(parents=True, exist_ok=True)
    asm = (OUT / "scale" / f"{scope}_{entry}" / "input.s").read_text()
    names = symbol_map(scope)
    names.pop(start, None)
    symbolic, new_data = rename(asm, scope, names)
    used = set(re.findall(r"\b[A-Za-z_]\w*\b", symbolic))
    vocab = {**vocab, **rewrite.VIEWS}
    ctx = context_text(vocab, base, used)
    results = []
    for mode, flags in (("typed", ("--valid-syntax", "--no-unk-inference")), ("ctx", ())):
        rc, code = m2c_run(m2c, symbolic, ctx, folder / mode, flags, compiler)
        if rc:
            results.append((mode, "m2c", None))
            continue
        code = normalize(code)
        decls, body = clean(code, name, vocab, base)
        decls, body = rewrite.repair(decls, body, names)
        body = rewrite.fields(restarts(body))
        decls, body = rewrite.call_views(body, decls, asm)
        body = rewrite.preserved_argument(body, decls, asm)
        if compiler == "ido":
            body = re.sub(r"M2C_UNK (arg[0-3])\b", r"int \1", body)
        if "field_800AF340[" in body:
            decls = [d for d in decls if "field_800AF340" not in d]
        if "sequence_state->" in body:
            decls = [d for d in decls if "wess_claim_slot" not in d]
        (folder / mode / "review.c").write_text(compose(decls, body))
        decls = unknown_prototypes(decls, body)
        if decls is None or re.search(r"\bM2C_|\?|\bunk-?[0-9A-F]+\b|\bunksp|\bsp[0-9A-F]+\b|saved_reg|//|/\*", body):
            results.append((mode, "unclean", None))
            continue
        body = readable(body)
        includes = ("action_calls.h", "restart.h") if "RESUME" in body else ("action_calls.h",)
        if "field_800AF340[" in body:
            includes += ("action_view.h",)
        if "sequence_state->" in body:
            includes += ("sequence.h",)
        source = compose(decls, body, includes)
        known = set(names.values())
        for lbl, a in re.findall(r"\b((?:func|field)_([0-9A-F]{8}))\b", source):
            if lbl not in known and lbl != name:
                new_data[int(a, 16)] = lbl
        links = "".join(f"{lbl} = 0x{a:08X};\n" for a, lbl in new_data.items())
        if "call_800328FC_live_a0" in body:
            new_data[0x800328FC] = "call_800328FC_live_a0"
            links += "call_800328FC_live_a0 = 0x800328FC;\n"
        got = check((name, start, scope, source, links, folder / mode, compiler, extra))
        if got is not None and got != goal:
            for tag, variant in rewrite.variants(body, asm):
                trial = compose(decls, variant, includes)
                if check((name, start, scope, trial, links, folder / mode, compiler, extra)) == goal:
                    mode, body, source, got = mode + "_" + tag, variant, trial, goal
                    break
        status = "exact" if got == goal else ("diff" if got else "build")
        results.append((mode, status, source if status == "exact" else None))
        if status == "exact":
            return dict(scope=scope, entry=entry, compiler=compiler, flags=extra, bytes=len(goal), mode=mode, status="exact",
                        restart="RESUME" in body, includes=includes,
                        source=source, decls=list(dict.fromkeys(decls)), body=body, data={f"{a:08X}": l for a, l in new_data.items()})
    return dict(scope=scope, entry=entry, compiler=compiler, flags=extra, bytes=len(goal), mode="-",
                status=",".join(f"{m}:{s}" for m, s, _ in results), source=None, data={})


def evidence(rom, results):
    """Classify each exact rewrite with the Task 6 boundary ladder.

    Accepted starts and ends feed back as anchors, so a draft flanked by
    newly accepted neighbours is re-examined until nothing changes.
    """
    from review import boundary, sources
    regions = layout()[0]
    regs = {r.name: r for r in regions}
    incoming, pointers = sources(rom, regions)
    stored = extent.stored_callbacks(rom, regs)
    slots = extent.table_slots(regs)
    pointers = {key: [p for p in sites if p not in slots] for key, sites in pointers.items()}
    pointers = {key: sites for key, sites in pointers.items() if sites}
    independent, closed = extent.anchors()
    tiers = {(r["scope"], r["entry"]): r["tier"] for r in rows(OUT / "scale" / "live-all.tsv")}
    starts = {(r["scope"], int(r["start"], 16)) for r in native.records()}
    ends = {(r["scope"], int(r["end"], 16)) for r in native.records()}
    proofs = {}
    changed = True
    while changed:
        changed = False
        for x in results:
            if x["status"] != "exact":
                continue
            key = (x["scope"], x["entry"])
            reg = regs[x["scope"]]
            pc = int(x["entry"], 16)
            off = pc - reg.vma + reg.start
            words = [w for w, in struct.iter_unpack(">I", rom[off:off + x["bytes"]])]
            row = dict(scope=x["scope"], entry=x["entry"], tier=tiers[key])
            proof = boundary(row, words, incoming, pointers, (ends, starts))
            ident = (x["scope"], pc)
            x["pointer_offsets"] = [f"{v:X}" for v in pointers.get(ident, [])]
            if proof == "weak":
                previous = struct.unpack_from(">I", rom, off - 8)[0] if off >= reg.start + 8 else None
                proof = extent.leaf(ident, words, pointers, independent | starts, closed | ends, previous)
            x["stores"] = [f"{s}/{a:08X}" for s, a in sorted(stored.get(ident, ()))]
            if (proof == "weak" and len(x["stores"]) >= 2
                    and (x["scope"], pc + x["bytes"]) in starts
                    and words.count(0x03E00008) == 1):
                proof = "stored-entry"
            if proof == "weak" and any(s != x["scope"] or not pc <= site < pc + x["bytes"]
                                       for s, site in incoming.get((x["scope"], pc), ())):
                # A direct transfer from outside marks the entry; a sole
                # terminal return and an established successor mark the end.
                if words.count(0x03E00008) == 1 and (x["scope"], pc + x["bytes"]) in starts:
                    proof = "called-return"
            if ident == ("global", 0x8008FB70):
                proof = "sdk-review"  # Task 6 hold, no known signature
            if proofs.get(key) != proof:
                proofs[key] = proof
                if proof in ACCEPTED:
                    starts.add((x["scope"], pc))
                    ends.add((x["scope"], pc + x["bytes"]))
                    changed = True
    for x in results:
        x["evidence"] = proofs.get((x["scope"], x["entry"]), "-")
    return results


def unit_name(scope, entry):
    if scope == "global":
        return "segment_" + entry[:4].lower()
    return scope.replace("overlay_", "") + "_segment"


def declared(decl):
    m = re.match(r"^extern [^;(]*?\b(\w+)\s*(?:\(|\[|;)", decl)
    return m[1] if m else None


def write(results):
    """Write accepted exact rewrites into new units; returns rows added."""
    accepted = sorted((x for x in results if x["status"] == "exact" and x["evidence"] in ACCEPTED),
                      key=lambda x: (x["scope"], x["entry"]))
    taken = [(r["scope"], int(r["start"], 16), int(r["end"], 16)) for r in native.records()]
    accepted = [x for x in accepted if not any(
        sc == x["scope"] and a < int(x["entry"], 16) + x["bytes"] and int(x["entry"], 16) < e
        for sc, a, e in taken)]
    units = defaultdict(list)
    previous = None
    for x in accepted:
        if x["compiler"] == "ido":
            if previous != (x["scope"], int(x["entry"], 16)):
                base_unit = "audio_" + x["entry"]
            previous = (x["scope"], int(x["entry"], 16) + x["bytes"])
        else:
            base_unit = unit_name(x["scope"], x["entry"])
            if x["flags"]:
                base_unit += "_no_skip"
        if x["scope"] != "global":
            # Two banks can start with distinct functions at the same VMA.
            label = "func_" + x["entry"]
            x["body"] = re.sub(r"\b" + label + r"\b", x["scope"] + "_" + label, x["body"])
        for n in range(20):
            unit = base_unit + ("" if n == 0 else "_" + "bcdefghijklmnopqrstu"[n - 1])
            if has_unit(unit):
                continue
            if x["flags"] != native.UNIT_FLAGS.get(unit, []):
                continue
            have = {declared(d): d for y in units[unit] for d in y["decls"]}
            mine = {declared(d): d for d in x["decls"]}
            if all(have.get(k, v) == v for k, v in mine.items()):
                units[unit].append(x)
                break
        else:
            raise ValueError(f"No compatible unit for {x['scope']} {x['entry']} {x['flags']}")
    added = []
    symbols = {}
    for unit, items in sorted(units.items()):
        path = destination(unit, {x["scope"] for x in items})
        path.parent.mkdir(parents=True, exist_ok=True)
        if path.exists():
            raise SystemExit(f"{path} exists; refusing to overwrite")
        decls = list(dict.fromkeys(d for x in items for d in x["decls"]))
        text = ("/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.\n"
                " * Prototypes for unnamed callees record observed argument use only. */\n"
                + "".join(f'#include "{h}"\n' for h in dict.fromkeys(h for x in items for h in x["includes"]))
                + "".join(d + "\n" for d in decls) + "\n"
                + "\n".join(x["body"] for x in items))
        path.write_text(text)
        for x in items:
            start = int(x["entry"], 16)
            added.append(dict(start=x["entry"], end=f"{start + x['bytes']:08X}", unit=unit,
                              name=("" if x["scope"] == "global" else x["scope"] + "_") + "func_" + x["entry"], status="match", compiler=x["compiler"],
                              scope=x["scope"]))
            for a, lbl in x["data"].items():
                symbols.setdefault((x["scope"] if int(a, 16) >= BASE else "global", lbl), a)
    with open("config/functions.tsv", "a") as f:
        for r in added:
            f.write("\t".join(r[k] for k in ("start", "end", "unit", "name", "status",
                                              "compiler", "scope")) + "\n")
    existing = {}
    for scope in {s for s, _ in symbols}:
        path = Path("config/symbols.ld") if scope == "global" else Path("config") / (scope + ".ld")
        existing[scope] = set(re.findall(r"^\s*(\w+)\s*=", path.read_text(), re.M))
    for (scope, lbl), a in sorted(symbols.items()):
        if lbl in existing[scope] or lbl in {r["name"] for r in native.records()}:
            continue
        path = Path("config/symbols.ld") if scope == "global" else Path("config") / (scope + ".ld")
        with open(path, "a") as f:
            f.write(f"{lbl} = 0x{a};\n")
    return added


def main():
    p = argparse.ArgumentParser()
    p.add_argument("rom")
    p.add_argument("m2c")
    p.add_argument("--only")
    p.add_argument("-j", type=int, default=4)
    p.add_argument("--write", action="store_true")
    a = p.parse_args()
    rom = read_rom(a.rom)
    regions = {r.name: r for r in layout()[0]}
    vocab, base = vocabulary()
    only = set(a.only.split(",")) if a.only else None
    jobs = []
    for r in candidates(only):
        reg = regions[r["scope"]]
        off = int(r["entry"], 16) - reg.vma + reg.start
        jobs.append((r, a.m2c, vocab, base, rom[off:off + int(r["bytes"])]))
    ROOT.mkdir(parents=True, exist_ok=True)
    with Pool(a.j) as pool:
        results = pool.map(attempt, jobs)
    results = evidence(rom, results)
    (ROOT / "results.json").write_text(json.dumps(results, indent=1))
    print(Counter(x["evidence"] for x in results if x["status"] == "exact"))
    if a.write:
        added = write(results)
        print(len(added), "functions written")
    c = Counter(x["status"].split(",")[0] if x["status"] == "exact" else "other" for x in results)
    print(c, sum(x["bytes"] for x in results if x["status"] == "exact"), "exact bytes")


if __name__ == "__main__":
    main()
