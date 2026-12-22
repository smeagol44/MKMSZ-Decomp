"""Which host ABIs can build the unmodified game code with the target's record layouts. Media-free.

Operation Delta X. Delta IV to IX measured two host ABIs, GCC -m32 and -m64,
and found 870 units that read a record whose layout moves at 64 bits. This
tool asks the question per host ABI, for the platforms a native build would
ship on, and answers it three ways:

1. Layout identity. Every record of the layout probe (tools/layout_probe.py),
   measured by Clang for each ABI and compared with Clang's big-endian o32
   MIPS layout: size, alignment and every named member offset.
2. Compilation with the target layout assertions in force. A temporary copy
   of src/ under host profile v2 (MIPS register bindings and barrier clobbers
   removed, generated prototypes for the C99 units, tools/dependency_core.py)
   but with every layout assertion left unchanged, compiled for each ABI.
   An ABI whose records differ is rejected by the assertions, as the target
   rules require. Nothing is neutralized.
3. A full-tree link for each ABI with a linker here: ELF (ld.lld), COFF
   (lld-link) and WebAssembly (wasm-ld). Every reference that is not C is
   bound to a generated placeholder of its class, as in Delta IX.

Production files are never modified and nothing is executed. Bit-field
allocation and byte order are not measured by offsets: big-endian o32 and
little-endian hosts place bit-fields and bytes differently whatever the
offsets (docs/campaigns/delta/delta10.md).
"""

import argparse
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass, field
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
import layout_probe  # noqa: E402
import native_readiness as nr  # noqa: E402
import platform_identity  # noqa: E402
import portability  # noqa: E402

SCHEMA = 1
METHOD = "delta10-v1"
OUT = Path("build/host-abi.json")


@dataclass(frozen=True)
class Abi:
    name: str
    platform: str
    driver: str                 # "gcc" or "clang"
    args: tuple                 # compiler arguments that select the ABI
    layout: tuple               # Clang arguments for the layout probe of the same ABI
    link: str = ""              # "elf", "coff", "wasm" or "" (compile only)
    note: str = ""
    underscore: bool = False    # C names carry a leading underscore in objects
    extra: tuple = ()           # compile flags after the profile's own


ABIS = (
    Abi("gcc-m32", "Linux x86", "gcc", ("-m32",), ("-target", "i686-linux-gnu"), "elf",
        "the i386 System V ABI aligns long long and double to 4 inside records"),
    Abi("gcc-m32-align-double", "Linux x86", "gcc", ("-m32", "-malign-double"),
        ("-target", "i686-linux-gnu", "-malign-double"), "elf",
        "i386 with 8-byte alignment of long long and double, as o32"),
    Abi("gcc-x32", "Linux x86-64 (x32)", "gcc", ("-mx32",), ("-target", "x86_64-linux-gnux32"), "elf",
        "64-bit registers, 32-bit pointers; needs kernel x32 support to run"),
    Abi("gcc-m64", "Linux x86-64", "gcc", ("-m64",), ("-target", "x86_64-linux-gnu"), "elf"),
    Abi("windows-i686-mingw", "Windows x86", "clang", ("-target", "i686-w64-windows-gnu", "-mno-ms-bitfields"),
        ("-target", "i686-w64-windows-gnu", "-mno-ms-bitfields"), "coff",
        "MinGW with GCC bit-field allocation", True),
    Abi("windows-i686-msvc", "Windows x86", "clang", ("-target", "i686-pc-windows-msvc"),
        ("-target", "i686-pc-windows-msvc"), "coff", "Microsoft record layout, including bit-fields", True),
    Abi("windows-x86_64", "Windows x86-64", "clang", ("-target", "x86_64-w64-windows-gnu"),
        ("-target", "x86_64-w64-windows-gnu"), "coff"),
    Abi("linux-armv7", "Linux ARM 32-bit", "clang", ("-target", "armv7-linux-gnueabihf"),
        ("-target", "armv7-linux-gnueabihf"), "elf"),
    Abi("linux-aarch64", "Linux ARM 64-bit", "clang", ("-target", "aarch64-linux-gnu"),
        ("-target", "aarch64-linux-gnu"), "elf"),
    Abi("macos-arm64", "macOS", "clang", ("-target", "arm64-apple-macos11",),
        ("-target", "arm64-apple-macos11"), "", "", True),
    Abi("wasm32", "WebAssembly", "clang", ("-target", "wasm32-unknown-unknown"),
        ("-target", "wasm32-unknown-unknown"), "wasm",
        "no common symbols: Clang 18's WebAssembly back end crashes on them", extra=("-fno-common",)),
)
BY_NAME = {a.name: a for a in ABIS}

# Clang mirrors host profile v2: implicit declarations stay errors, the two C89
# conversions that GCC 2.7.2 accepted are warnings. Clang 16+ makes the others errors.
CLANG_FLAGS = ["-std=gnu99", "-ffreestanding", "-nostdinc", "-fcommon", "-fgnu89-inline", "-O0", "-c",
               "-fno-pic", "-w", "-Werror=implicit-function-declaration", "-Werror=implicit-int",
               "-Wno-error=int-conversion", "-Wno-error=incompatible-pointer-types",
               "-Wno-error=incompatible-function-pointer-types", "-Wno-error=return-type",
               "-fno-stack-protector", "-fno-exceptions", "-fno-asynchronous-unwind-tables"]
CLANG_ERROR = re.compile(r"^(?P<file>[^:\n]+):(?P<line>\d+):(?P<col>\d+): (?:fatal )?error: (?P<msg>.+)$", re.M)
NEGATIVE = re.compile(r"'(check_\w+)' declared as an array with a negative size")


def layouts(root, clang):
    """The layout probe for every ABI, compared with Clang's o32 layout."""
    probe = layout_probe.probe(root, cc1=None, clang_target=clang, abis={a.name: list(a.layout) for a in ABIS})
    types, found = probe["types"], layout_probe.assertions(root)
    out = {}
    for a in ABIS:
        same, moved, align_only = [], [], []
        for n, t in types.items():
            ref, got = t["target_clang"], t[a.name]
            if (ref["size"], ref["offsets"]) != (got["size"], got["offsets"]):
                moved.append(n)
            elif ref["align"] != got["align"]:
                align_only.append(n)
            else:
                same.append(n)
        fails = []
        for asrt in found:
            for typ, size in asrt["expected"].items():
                r = types.get(f"{typ}@{asrt['file']}") or types.get(typ)
                if r and r[a.name]["size"] != size:
                    fails.append(dict(assertion=asrt["name"], file=asrt["file"], type=typ, expected=size,
                                      got=r[a.name]["size"]))
        out[a.name] = dict(identical=len(same), moved=len(moved), alignment_only=len(align_only),
                           moved_types=sorted(moved), alignment_types=sorted(align_only),
                           assertion_sizes=sum(len(x["expected"]) for x in found), assertion_failures=fails,
                           bitfield_types_moved=sorted(n for n in moved if types[n]["bitfields"]))
    # Control: Clang's i386 and x86-64 layouts must equal GCC's.
    control = {}
    for abi, gcc in (("gcc-m32", "m32"), ("gcc-m64", "m64")):
        diff = [n for n, t in types.items() if t[abi] != t[gcc]]
        control[abi] = dict(gcc_equal=not diff, differ=sorted(diff))
    return dict(types=len(types), bitfield_types=probe["summary"]["bitfield_types"],
                pointer_bearing=probe["summary"]["pointer_bearing"], abis=out, gcc_control=control,
                type_rows={n: {k: t[k] for k in ("file", "kind", "pointer", "bitfields")} for n, t in types.items()})


# ---------------------------------------------------------------------------
# The assertion-preserving tree


def keep_layout_profile(text):
    """Host profile v1 without the layout neutralization: bindings and clobbers only."""
    text, n = nr.REGISTER_BINDING.subn("", text)
    count = [0]

    def barrier(m):
        stmt, k = nr.MIPS_CLOBBER.subn("", m[0])
        count[0] += k
        return stmt
    return nr.BARRIER.sub(barrier, text), n + count[0]


def mirror(root, dest, keep_layout=True):
    for path in (root / "src").rglob("*"):
        if path.suffix in (".c", ".h") and path.is_file():
            out = dest / path.relative_to(root)
            out.parent.mkdir(parents=True, exist_ok=True)
            text = path.read_text(errors="replace")
            out.write_text(keep_layout_profile(text)[0] if keep_layout else nr.host_profile(text)[0])


def prototypes(root, cc, units, work, jobs):
    """Host profile v2's generated prototypes: {unit: [prototype]} (tools/dependency_core.py)."""
    tree = work / "proto-tree"
    nr.mirror(root, tree)
    strict = portability.strict_flags(cc)
    relaxed = nr.relaxed_flags(cc)

    def v1(rel):
        obj = work / "proto-v1" / (Path(rel).stem + ".o")
        ok, errs, _ = nr.compile_unit(cc, 32, tree, rel, obj, strict)
        if not ok and errs == ["c-strictness"]:
            o = work / "proto-rx" / (Path(rel).stem + ".o")
            if nr.compile_unit(cc, 32, tree, rel, o, relaxed)[0]:
                return rel, "pending", nr.symbols(o)
        return rel, ok, nr.symbols(obj) if ok else (set(), set())
    with ThreadPoolExecutor(jobs) as pool:
        done = list(pool.map(v1, units))
    definer = {}
    for rel, state, (defined, _) in done:
        for s in defined:
            definer.setdefault(s, rel)
    flags2 = dc.v2_flags(strict)
    out = {}
    for rel, state, _ in done:
        if state != "pending":
            continue
        implicit = dc.compile_v2(cc, 32, tree, rel, work / "proto-probe.o", flags2)[3]
        protos = [p for p in (dc.prototype(cc, tree, definer[n], n, work) for n in implicit if n in definer) if p]
        if protos:
            out[rel] = protos
    return out


def compile_abi(abi, cc, tree, rel, obj, flags2):
    """(ok, error categories, layout assertions that failed) for one unit."""
    obj.parent.mkdir(parents=True, exist_ok=True)
    inc = [f"-I{tree / 'src/n64/include'}", f"-I{tree / 'src'}"]
    if abi.driver == "gcc":
        cmd = [cc, *abi.args, *nr.FLAGS, *flags2, *inc, "-fdiagnostics-format=json", str(tree / rel), "-o", str(obj)]
        p = subprocess.run(cmd, capture_output=True, text=True, env=dict(os.environ, LC_ALL="C"))
        import portability_audit
        errs, checks = set(), set()
        for e in nr.diagnostics(p.stderr):
            if e["kind"] in ("error", "fatal error"):
                errs.add(portability_audit.object_error(e))
                m = layout_probe.ASSERT.search(e["message"]) or re.search(r"(check_\w+)", e["message"])
                if m and "layout-assertion" in errs:
                    checks.add(m[1])
    else:
        cmd = ["clang", *abi.args, *CLANG_FLAGS, *abi.extra, *inc, str(tree / rel), "-o", str(obj)]
        p = subprocess.run(cmd, capture_output=True, text=True, env=dict(os.environ, LC_ALL="C"))
        errs, checks = set(), set()
        for m in CLANG_ERROR.finditer(p.stderr):
            neg = NEGATIVE.search(m["msg"])
            if neg:
                errs.add("layout-assertion")
                checks.add(neg[1])
            elif "implicit declaration" in m["msg"] or "implicit int" in m["msg"] or \
                    "type specifier missing" in m["msg"]:
                errs.add("c-strictness")
            else:
                errs.add("other")
    if bool(p.returncode) != bool(errs):
        raise RuntimeError(f"unexplained compiler exit {p.returncode}: {' '.join(cmd)}\n{p.stderr[:600]}")
    if errs and obj.exists():
        obj.unlink()
    return not errs, sorted(errs), sorted(checks), (p.stderr.strip().splitlines()[:3] if errs else [])


# ---------------------------------------------------------------------------
# Link proof


def nm(obj, underscore):
    """(defined, undefined) external C names of an object of any format."""
    p = subprocess.run(["llvm-nm", "--extern-only", "--no-sort", str(obj)], capture_output=True, text=True)
    defined, undefined = set(), set()
    for line in p.stdout.splitlines():
        parts = line.split()
        if len(parts) < 2:
            continue
        kind, name = parts[-2], parts[-1]
        if underscore:
            if not name.startswith("_"):
                continue
            name = name[1:]
        (undefined if kind == "U" else defined).add(name)
    return defined, undefined


def symbol_tables(objs, underscore):
    """nm() of each object, in order, read in parallel (Delta XI)."""
    with ThreadPoolExecutor(os.cpu_count() or 2) as pool:
        return list(pool.map(lambda o: nm(o, underscore), objs))


# Compiler runtime of the host ABI: MSVC's 64-bit division and floating point marker, ARM EABI helpers.
HOST_HELPERS = {"_aulldiv", "_aullrem", "_alldiv", "_allrem", "_allmul", "_allshl", "_allshr", "_aullshr",
                "_fltused", "memcpy", "memset", "memmove", "memcmp"}
LINKER_DEFINED = {"wasm": {"__stack_pointer", "__memory_base", "__table_base"}}
FUNCTION_CLASSES = {dc.PLATFORM, dc.RUNTIME, dc.REVERSE, "host-runtime", "alias"}


def wasm_kinds(obj):
    """{undefined symbol: "FUNCTION" or "DATA"} of a WebAssembly object, which types every symbol."""
    p = subprocess.run(["llvm-readobj", "--symbols", str(obj)], capture_output=True, text=True)
    out, name, kind = {}, None, None
    for line in p.stdout.splitlines():
        line = line.strip()
        if line.startswith("Name: "):
            name = line[6:]
        elif line.startswith("Type: "):
            kind = line[6:].split()[0]
        elif line.startswith("Flags") and "0x10" in line and name:
            out[name] = kind
    return out


def placeholder_source(classes, kinds=None):
    """C for one placeholder per missing symbol: a trapping function or a byte of data."""
    lines = ["/* generated by tools/host_abi.py: link placeholders, never executed */"]
    for sym, cls in sorted(classes.items()):
        kind = (kinds or {}).get(sym)
        if kind == "FUNCTION" or (kind is None and cls in FUNCTION_CLASSES):
            lines.append(f"void {sym}(void) {{ __builtin_trap(); }}")
        else:
            lines.append(f"char {sym}[16];")
    lines.append("void delta10_entry(void) {}")
    return "\n".join(lines) + "\n"


COMPAT = ROOT / "experiments/delta10/compat"


def compat_services():
    """{platform key: symbol} that the Delta X compatibility layer implements."""
    rows = [l.rstrip("\n").split("\t") for l in (COMPAT / "services.tsv").read_text().splitlines()[1:]]
    return {k: sym for k, sym, _ in rows}


def compat_objects(abi, cc, work):
    """The compatibility layer compiled for one ABI, or None."""
    out = []
    for src in ("services.c", "runtime64.c"):
        obj = work / f"compat-{abi.name}-{src}.o"
        tool = cc if abi.driver == "gcc" else "clang"
        cmd = [tool, *abi.args, "-ffreestanding", "-fno-builtin", "-fno-pic", "-O2", "-w", *abi.extra,
               f"-I{COMPAT.parent}", "-c", str(COMPAT / src), "-o", str(obj)]
        if subprocess.run(cmd, capture_output=True, text=True).returncode:
            return None
        out.append(obj)
    return out


def link_abi(abi, cc, objs, canon, aliases, work, compat=None, tag=""):
    """Full-tree link. With compat ({key: symbol} and its objects), the layer's routines replace
    the placeholders of the platform keys it implements, through each label the code uses."""
    services, extra = compat or ({}, [])
    defined, undefined = set(), set()
    for d, u in symbol_tables(extra, abi.underscore):
        defined |= d
        undefined |= u
    provided_by_compat = set(defined)
    produced_refs = set()
    for d, u in symbol_tables(objs, abi.underscore):
        defined |= d
        undefined |= u
        produced_refs |= u
    duplicates = sorted(provided_by_compat & (defined - provided_by_compat)) if extra else []
    missing = undefined - defined
    bind_alias = {a: t for a, t in aliases.items() if a in missing and t in defined}
    implemented = {s: canon[s]["key"] for s in produced_refs & provided_by_compat
                   if canon.get(s, {}).get("key") in services}
    for sym in sorted(missing - set(bind_alias)):
        key = canon.get(sym, {}).get("key")
        if key in services and services[key] in provided_by_compat:
            implemented[sym] = key
            if sym != services[key]:
                bind_alias[sym] = services[key]
    classes, by_class = {}, Counter()
    for sym in sorted(missing - set(bind_alias) - set(implemented)):
        cls = dc.classify(sym, {}, set(), {}, canon)[0]
        if sym in LINKER_DEFINED.get(abi.link, ()):
            continue
        if cls == dc.UNRESOLVED and (sym in HOST_HELPERS or sym.startswith("__aeabi_")):
            cls = "host-runtime"
        classes[sym] = cls
        by_class[cls] += 1
    kinds, mixed = None, []
    if abi.link == "wasm":
        # wasm-ld has no --defsym: an alias label is bound to a placeholder and counted apart.
        for a in bind_alias:
            classes[a] = "alias"
        by_class["alias"] = len(bind_alias)
        bind_alias = {}
        uses = defaultdict(set)
        with ThreadPoolExecutor(os.cpu_count() or 2) as pool:
            for kinds_of in pool.map(wasm_kinds, objs):
                for sym, k in kinds_of.items():
                    uses[sym].add(k)
        kinds = {sym: ("FUNCTION" if "FUNCTION" in k else "DATA") for sym, k in uses.items()}
        mixed = sorted(sym for sym, k in uses.items() if len(k) > 1)
    src = work / f"placeholders-{abi.name}{tag}.c"
    src.write_text(placeholder_source(classes, kinds))
    pobj = work / f"placeholders-{abi.name}{tag}.o"
    if abi.driver == "gcc":
        c = subprocess.run([cc, *abi.args, "-ffreestanding", "-fno-pic", "-fcommon", "-c", "-w", str(src), "-o", str(pobj)],
                           capture_output=True, text=True)
    else:
        c = subprocess.run(["clang", *abi.args, "-ffreestanding", "-fno-pic", "-c", "-w", str(src), "-o", str(pobj)],
                           capture_output=True, text=True)
    if c.returncode:
        return dict(ok=False, stage="placeholders", errors=c.stderr.splitlines()[:8])
    rsp = work / f"link-{abi.name}{tag}.rsp"
    out = work / f"full-{abi.name}{tag}"
    objs = [*objs, *extra]
    if abi.link == "elf":
        emu = {"gcc-m32": "elf_i386", "gcc-m32-align-double": "elf_i386", "gcc-x32": "elf32_x86_64",
               "gcc-m64": "elf_x86_64", "linux-armv7": "armelf_linux_eabi", "linux-aarch64": "aarch64linux"}[abi.name]
        rsp.write_text("\n".join([*map(str, objs), str(pobj),
                                  *(f"--defsym={a}={t}" for a, t in sorted(bind_alias.items()))]) + "\n")
        cmd = ["ld.lld", "-m", emu, "-static", "--no-undefined", "-e", "delta10_entry", f"@{rsp}", "-o", str(out)]
    elif abi.link == "coff":
        machine = "X86" if "i686" in abi.name else "X64"
        rsp.write_text("\n".join([*map(str, objs), str(pobj),
                                  *(f"/alternatename:{'_' if abi.underscore else ''}{a}={'_' if abi.underscore else ''}{t}"
                                    for a, t in sorted(bind_alias.items()))]) + "\n")
        cmd = ["lld-link", f"/machine:{machine}", "/nodefaultlib", "/subsystem:console", "/entry:delta10_entry",
               "/force:multipleres", f"@{rsp}", f"/out:{out}.exe"]
    elif abi.link == "wasm":
        rsp.write_text("\n".join([*map(str, objs), str(pobj),
                                  *(f"--defsym={a}={t}" for a, t in sorted(bind_alias.items()))]) + "\n")
        cmd = ["wasm-ld", "--no-entry", "--export=delta10_entry", "--error-limit=0", f"@{rsp}", "-o", f"{out}.wasm"]
    else:
        return None
    p = subprocess.run(cmd, capture_output=True, text=True)
    all_errors = [l for l in (p.stderr + p.stdout).splitlines() if "error" in l.lower()]
    errors = all_errors[:12]
    # WebAssembly types every symbol: a label used as code in one unit and as data in
    # another cannot link. Each is a code address held as data (or the reverse).
    mismatched = sorted({l.split("symbol type mismatch: ", 1)[1].strip() for l in all_errors
                         if "symbol type mismatch: " in l})
    warn_lines = [l.split("warning: ", 1)[1] for l in (p.stderr + p.stdout).splitlines() if "warning: " in l]
    warnings = Counter(re.sub(r":.*", "", w)[:60] for w in warn_lines)
    # wasm-ld types every call: a caller and callee that disagree get a trapping stub.
    signature = sorted({w.split("function signature mismatch: ", 1)[1].strip() for w in warn_lines
                        if w.startswith("function signature mismatch: ")})
    named = {c: sorted(s for s, k in classes.items() if k == c) for c in ("host-runtime", dc.UNRESOLVED, dc.RUNTIME)}
    return dict(ok=p.returncode == 0, linker=cmd[0], objects=len(objs), placeholders=len(classes),
                implemented_symbols=len(implemented), implemented_keys=len(set(implemented.values())),
                duplicate_definitions=duplicates,
                named={k: v for k, v in named.items() if v}, type_mismatches=mismatched, used_as_code_and_data=mixed,
                signature_mismatches=signature,
                signature_mismatches_c=sorted(set(signature) & (defined - provided_by_compat)),
                other_errors=sum("symbol type mismatch" not in l for l in all_errors),
                placeholders_by_class=dict(sorted(by_class.items())), aliases=len(bind_alias),
                errors=errors, warning_kinds=dict(warnings.most_common(6)))


# ---------------------------------------------------------------------------


def available(abi, cc):
    tool = cc if abi.driver == "gcc" else "clang"
    if not shutil.which(tool):
        return False, f"{tool} not found"
    probe = subprocess.run([tool, *abi.args, "-ffreestanding", "-nostdinc", "-c", "-x", "c", "-", "-o", os.devnull],
                           input="int x;", capture_output=True, text=True)
    if probe.returncode:
        return False, (probe.stderr.strip().splitlines() or ["compiler rejects the ABI"])[0]
    linker = {"elf": "ld.lld", "coff": "lld-link", "wasm": "wasm-ld"}.get(abi.link)
    return True, (None if not linker or shutil.which(linker) else f"{linker} not found")


def measure(root=Path("."), cc="gcc", jobs=None, link=True, abis=None):
    root = Path(root).resolve()
    jobs = jobs or os.cpu_count() or 2
    clang = shutil.which("clang")
    if not clang:
        raise SystemExit("host_abi.py needs Clang for the layout probe and the cross ABIs")
    chosen = [BY_NAME[n] for n in abis] if abis else list(ABIS)
    units = nr.inventory(root)
    targets = nr.target_symbols(root)
    canon = dc.canonical_providers(root, targets, platform_identity.load(dc.IDENTITIES))
    aliases = {a: t["target"] for a, t in targets.items() if t["kind"] == "c-alias"}
    strict = portability.strict_flags(cc)
    flags2 = dc.v2_flags(strict)
    result = dict(schema=SCHEMA, method=METHOD, units=len(units),
                  exact_functions=sum(len(u["functions"]) for u in units.values()),
                  compiler=subprocess.check_output([cc, "--version"], text=True).splitlines()[0],
                  clang=subprocess.check_output([clang, "--version"], text=True).splitlines()[0],
                  layouts=layouts(root, clang), abis={})
    with tempfile.TemporaryDirectory() as temp:
        work = Path(temp)
        protos = prototypes(root, cc, units, work, jobs)
        tree = work / "keep-layout"
        mirror(root, tree, keep_layout=True)
        for rel, ps in protos.items():
            dc.apply_prototypes(tree, rel, ps)
        result["prototypes"] = {r: len(p) for r, p in sorted(protos.items())}
        for abi in chosen:
            ok, why = available(abi, cc)
            entry = dict(platform=abi.platform, args=list(abi.args), note=abi.note, available=ok, reason=why)
            result["abis"][abi.name] = entry
            if not ok:
                continue

            def one(rel):
                obj = work / abi.name / (Path(rel).stem + ".o")
                return rel, obj, *compile_abi(abi, cc, tree, rel, obj, flags2)
            with ThreadPoolExecutor(jobs) as pool:
                done = list(pool.map(one, units))
            compiled = [d for d in done if d[2]]
            cats, checks = Counter(), Counter()
            only_layout = 0
            for rel, obj, okk, errs, chk, _ in done:
                if not okk:
                    cats.update(errs)
                    checks.update(chk)
                    only_layout += errs == ["layout-assertion"]
            entry.update(compiled=len(compiled), rejected=len(units) - len(compiled),
                         rejected_by=dict(sorted(cats.items())), rejected_only_by_layout=only_layout,
                         failing_assertions=dict(checks.most_common()),
                         compiled_functions=sum(len(units[r]["functions"]) for r, *_ in compiled),
                         examples=[dict(unit=r, errors=e, first=m) for r, _, okk, e, _, m in done
                                   if not okk and e != ["layout-assertion"]][:6])
            if link and abi.link and why is None and len(compiled) == len(units):
                objs = [d[1] for d in compiled]
                entry["link"] = link_abi(abi, cc, objs, canon, aliases, work)
                layer = compat_objects(abi, cc, work) if abi.link != "wasm" else None
                if layer:
                    entry["link_compat"] = link_abi(abi, cc, objs, canon, aliases, work,
                                                    (compat_services(), layer), "-compat")
                elif abi.link == "wasm":
                    entry["link_compat"] = dict(ok=None, reason="wasm-ld cannot bind a label to another name")
    return result


def summary_lines(result):
    lines = [f"{result['units']} units, {result['exact_functions']} exact functions; "
             f"{result['layouts']['types']} records ({result['layouts']['bitfield_types']} with bit-fields)",
             f"{'ABI':24s} {'platform':20s} {'records same':>12s} {'moved':>6s} {'align':>6s} {'compiles':>9s} "
             f"{'layout-rejected':>15s}  link"]
    for name, e in result["abis"].items():
        lay = result["layouts"]["abis"][name]
        comp = f"{e.get('compiled', '-')}" if e["available"] else "n/a"
        link = e.get("link")
        ltxt = "-" if not link else ("ok" if link["ok"] else "FAILED") + f" ({link.get('linker', link.get('stage'))}, {link.get('placeholders', '?')} placeholders)"
        lines.append(f"{name:24s} {e['platform']:20s} {lay['identical']:12d} {lay['moved']:6d} {lay['alignment_only']:6d} "
                     f"{comp:>9s} {e.get('rejected_by', {}).get('layout-assertion', 0):15d}  {ltxt}")
    return lines


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--cc", default="gcc")
    ap.add_argument("--jobs", type=int)
    ap.add_argument("--abi", action="append", choices=sorted(BY_NAME), help="limit to these ABIs")
    ap.add_argument("--no-link", action="store_true")
    ap.add_argument("--out", type=Path, default=OUT)
    args = ap.parse_args(argv)
    result = measure(Path("."), args.cc, args.jobs, not args.no_link, args.abi)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(result, indent=1, sort_keys=True) + "\n")
    print("\n".join(summary_lines(result)))
    print(f"wrote {args.out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
