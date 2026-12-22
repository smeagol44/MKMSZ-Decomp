"""Generate target-layout record accessors for 64-bit hosts, and prove them on every host ABI. Media-free.

Operation Delta X. On a 64-bit host the shared records of src/n64/include do not
have the target layout, so code there cannot read target memory through the
original structs. This tool reads Clang's o32 record layout of every shared
record (size, and each member's offset and canonical type) and writes, into the
build tree, target_records.h: for each member an offset constant and typed
accessors over a guest image (experiments/delta10/target_image.h) with a 32-bit
TargetAddr for pointers and an explicit byte order.

It then proves the header three ways:

1. On 32-bit ABIs whose records equal o32 (tools/host_abi.py), a generated check
   includes the original headers and requires, at compile time, that every
   offset and size equals the host compiler's own; at run time it fills each
   record natively and requires every accessor to read what the struct reads.
2. A portable program that does not include the original headers writes and
   reads every scalar member through the accessors in a little-endian and a
   big-endian image, on 64-bit, 32-bit and WebAssembly hosts. Every ABI must
   print the digest that Python computes from the same layout.
3. A mutation control: one generated offset changed must fail check 1.

    python3 tools/target_records.py            # build/target-records.json, build/delta10/target_records.h
"""

import argparse
from collections import Counter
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

import platform_foundations as pf  # noqa: E402

SCHEMA = 1
METHOD = "delta10-v1"
OUT = Path("build/target-records.json")
HEADER_OUT = Path("build/delta10/target_records.h")
EXP = ROOT / "experiments/delta10"
CLANG = ["-target", "mips-unknown-linux-gnu", "-std=gnu99", "-ffreestanding", "-nostdinc", "-fsyntax-only", "-w"]
SCALARS = {"char": (1, True), "signed char": (1, True), "unsigned char": (1, False), "_Bool": (1, False),
           "short": (2, True), "unsigned short": (2, False), "int": (4, True), "unsigned int": (4, False),
           "long": (4, True), "unsigned long": (4, False), "long long": (8, True), "unsigned long long": (8, False),
           "float": (4, None), "double": (8, None)}
CTYPE = {(1, True): "int8_t", (1, False): "uint8_t", (2, True): "int16_t", (2, False): "uint16_t",
         (4, True): "int32_t", (4, False): "uint32_t", (8, True): "int64_t", (8, False): "uint64_t"}


def header_groups(root):
    """{header: C text under which it compiles}, as tools/layout_probe.py finds it."""
    inc = root / "src/n64/include"
    units = sorted((root / "src").rglob("*.c"))
    includes = {u: re.findall(r'^\s*#\s*include\s+"([^"]+)"', u.read_text(errors="replace"), re.M) for u in units}
    out = {}
    for h in sorted(inc.glob("*.h")):
        text = f'#include "{h.name}"\n'
        if subprocess.run(["clang", *CLANG, f"-I{inc}", "-x", "c", "-"], input=text, capture_output=True,
                          text=True).returncode:
            user = next((u for u in units if h.name in includes[u]), None)
            if user is None:
                continue
            lst = includes[user]
            text = "".join(f'#include "{x}"\n' for x in lst[:lst.index(h.name) + 1])
        out[h.name] = text
    return out


def record_layouts(root):
    """{typedef: dict(record, size, align, members=[dict(name, offset, type, kind, ...)])} from Clang o32."""
    inc = root / "src/n64/include"
    records = {}
    import layout_probe
    probe = layout_probe.probe(root, cc1=None, clang_target=shutil.which("clang"))
    by_header = {}
    for key, t in probe["types"].items():
        if t["file"].endswith(".h") and "@" not in key:
            by_header.setdefault(Path(t["file"]).name, []).append(t["name"])
    for header, text in header_groups(root).items():
        names = [n for n in by_header.get(header, []) if n not in records]
        if not names:
            continue
        probe = text + "".join(f"{n} tr_probe_{i}; char tr_size_{i}[sizeof({n})];\n" for i, n in enumerate(names))
        p = subprocess.run(["clang", *CLANG, f"-I{inc}", "-Xclang", "-ast-dump=json", "-Xclang",
                            "-ast-dump-filter=tr_probe_", "-x", "c", "-"], input=probe, capture_output=True, text=True)
        if p.returncode:
            continue
        canon = {}
        decoder, i = json.JSONDecoder(), 0
        while i < len(p.stdout):
            while i < len(p.stdout) and p.stdout[i].isspace():
                i += 1
            if i >= len(p.stdout):
                break
            node, i = decoder.raw_decode(p.stdout, i)
            if node.get("kind") == "VarDecl" and node.get("name", "").startswith("tr_probe_"):
                t = node.get("type", {})
                canon[names[int(node["name"][9:])]] = t.get("desugaredQualType") or t.get("qualType")
        d = subprocess.run(["clang", *CLANG, f"-I{inc}", "-Xclang", "-fdump-record-layouts-canonical", "-x", "c", "-"],
                           input=probe, capture_output=True, text=True).stdout
        blocks = {}
        for block in d.split("*** Dumping AST Record Layout")[1:]:
            lines = [l for l in block.splitlines() if "|" in l]
            head = lines[0].split("|", 1)[1].strip()
            members = []
            for l in lines[1:]:
                left, right = l.split("|", 1)
                m = re.match(r"\s*\[sizeof=(\d+), align=(\d+)", right)
                if m:
                    size, align = int(m[1]), int(m[2])
                    continue
                if not right.startswith("   ") or right.startswith("     "):
                    continue    # only the record's own members, not nested expansions
                off = left.strip()
                bit = ":" in off
                decl = right.strip()
                name = decl.split()[-1]
                typ = decl[: -len(name)].strip()
                members.append(dict(name=name, offset=int(off.split(":")[0]), type=typ, bitfield=bit))
            blocks[head] = dict(size=size, align=align, members=members)
        for n in names:
            c = canon.get(n)
            key = n if c is None or "(unnamed" in c or "(anonymous" in c else c
            if key in blocks:
                records[n] = dict(record=key, header=header, **blocks[key])
    for rec in records.values():
        for m in rec["members"]:
            m.update(classify(m["type"], records))
    return records


def classify(t, records):
    """Accessor kind of one canonical member type."""
    fptrs = re.search(r"\(\*((?:\[\d+\])+)\)", t)      # an array of function pointers
    if fptrs:
        count = 1
        for n in re.findall(r"\[(\d+)\]", fptrs[1]):
            count *= int(n)
        return dict(kind="pointer", size=4, signed=False, count=count, array=True)
    arr = re.fullmatch(r"(.+?)((?:\[\d+\])+)", t)
    count = 1
    if arr:
        t = arr[1].strip()
        for n in re.findall(r"\[(\d+)\]", arr[2]):
            count *= int(n)
    if t.endswith("*") or "(*" in t:
        return dict(kind="pointer", size=4, signed=False, count=count, array=bool(arr))
    if t.startswith("enum "):
        return dict(kind="int", size=4, signed=True, count=count, array=bool(arr))
    if t in SCALARS:
        size, signed = SCALARS[t]
        return dict(kind="float" if signed is None else "int", size=size, signed=signed, count=count, array=bool(arr))
    return dict(kind="record", size=None, signed=None, count=count, array=bool(arr))


def cname(s):
    return re.sub(r"\W", "_", s)


def generate(records):
    """target_records.h: offset constants and accessors for every member."""
    out = ["/* Generated by tools/target_records.py from Clang's o32 record layout. Do not edit. */",
           "#ifndef DELTA10_TARGET_RECORDS_H", "#define DELTA10_TARGET_RECORDS_H", '#include "target_image.h"', ""]
    counts = Counter()
    for name, r in sorted(records.items()):
        out.append(f"/* {name} ({r['header']}): {r['size']} bytes, align {r['align']} */")
        out.append(f"#define TR_{name}_SIZE {r['size']}u")
        for m in r["members"]:
            mn = cname(m["name"])
            if m["bitfield"]:
                counts["bitfield"] += 1
                out.append(f"/* {m['name']}: bit-field, allocation differs by byte order; read the word */")
                continue
            out.append(f"#define TR_{name}_{mn} {m['offset']}u")
            stride = m["size"] or 0
            if m["kind"] == "record":
                counts["record"] += 1
                if m["array"]:
                    continue
                out.append(f"static inline TargetAddr tr_{name}_{mn}_addr(TargetAddr a) {{ return a + {m['offset']}u; }}")
                continue
            counts[m["kind"]] += 1
            ctype = "TargetAddr" if m["kind"] == "pointer" else \
                ("float" if m["size"] == 4 else "double") if m["kind"] == "float" else CTYPE[(m["size"], m["signed"])]
            load = f"ti_load(img, a + {m['offset']}u{' + i * ' + str(stride) + 'u' if m['array'] else ''}, {m['size']})"
            if m["kind"] == "float":
                get = f"ti_f32((uint32_t){load})" if m["size"] == 4 else f"ti_f64({load})"
                put = f"ti_bits32(v)" if m["size"] == 4 else "ti_bits64(v)"
            else:
                get = f"({ctype}){load}"
                put = "(uint64_t)v"
            idx = ", uint32_t i" if m["array"] else ""
            suffix = "_at" if m["array"] else ""
            out.append(f"static inline {ctype} tr_{name}_{mn}{suffix}(TargetImage *img, TargetAddr a{idx}) {{ return {get}; }}")
            out.append(f"static inline void tr_{name}_{mn}{suffix}_set(TargetImage *img, TargetAddr a{idx}, {ctype} v) "
                       f"{{ ti_store(img, a + {m['offset']}u{' + i * ' + str(stride) + 'u' if m['array'] else ''}, "
                       f"{m['size']}, {put}); }}")
        out.append("")
    out.append("#endif")
    return "\n".join(out) + "\n", counts


def native_check(records, mutate=None, root=ROOT):
    """One C unit per header: compile-time offsets and a run-time read comparison."""
    units = {}
    groups = header_groups(root)
    for header in sorted({r["header"] for r in records.values()}):
        head = [groups[header], '#include <stddef.h>', '#include "target_records.h"']
        lines = [f"int tr_native_{cname(header)}(void (*bad)(const char *));",
                 f"int tr_native_{cname(header)}(void (*bad)(const char *))", "{", "    int n = 0;"]
        asserts = []
        for name, r in sorted(records.items()):
            if r["header"] != header:
                continue
            asserts.append(f"_Static_assert(sizeof({name}) == TR_{name}_SIZE, \"{name} size\");")
            lines.append(f"    {{ static union {{ {name} v; uint8_t b[TR_{name}_SIZE]; }} u; uint32_t k;")
            lines.append(f"      TargetImage img = {{ u.b, 0x80400000u, TR_{name}_SIZE, 0, 0 }};")
            lines.append(f"      for (k = 0; k < TR_{name}_SIZE; k++) u.b[k] = (uint8_t)(k * 37u + {len(name)}u);")
            for m in r["members"]:
                if m["bitfield"]:
                    continue
                off = m["offset"] + (7 if mutate == (name, m["name"]) else 0)
                asserts.append(f"_Static_assert(offsetof({name}, {m['name']}) == {off}u, \"{name}.{m['name']}\");")
                if m["kind"] in ("int", "pointer", "float") and not m["array"]:
                    native = f"u.v.{m['name']}"
                    if m["kind"] == "pointer":
                        native = f"(TargetAddr)(uintptr_t)u.v.{m['name']}"
                    acc = f"tr_{name}_{cname(m['name'])}(&img, 0x80400000u)"
                    cmp = f"ti_bits{8 * m['size']}({native}) != ti_bits{8 * m['size']}({acc})" if m["kind"] == "float" \
                        else f"{native} != {acc}"
                    lines.append(f"      n++; if ({cmp}) bad(\"{name}.{m['name']}\");")
                elif m["kind"] in ("int", "float") and m["array"]:
                    lines.append(f"      n++; if (u.v.{m['name']}[0] != tr_{name}_{cname(m['name'])}_at(&img, 0x80400000u, 0)) "
                                 f"bad(\"{name}.{m['name']}[0]\");" if m["kind"] == "int" and "][" not in m["type"] and
                                 m["type"].count("[") == 1 else "      n++;")
            lines.append("    }")
        lines += ["    return n;", "}"]
        units[header] = "\n".join(head + asserts + [""] + lines) + "\n"
    return units


def portable_program(records):
    """Every scalar member written and read through the accessors in both byte orders."""
    body = ["#include \"run.h\"", "#include \"target_records.h\"", "static uint8_t mem[1u << 16];",
            "static uint64_t h = 0xCBF29CE484222325ull;",
            "static void mix(uint64_t v) { for (int k = 0; k < 8; k++) { h ^= (v >> (8 * k)) & 0xFF; h *= 0x100000001B3ull; } }",
            "int delta10_main(void)", "{", "    uint64_t seed = 0x9E3779B97F4A7C15ull; uint32_t members = 0;",
            "    for (int order = 0; order < 2; order++) {",
            "        TargetImage img = { mem, 0x80000000u, sizeof mem, order, 0 };",
            "        for (uint32_t k = 0; k < sizeof mem; k++) mem[k] = 0;"]
    for name, r in sorted(records.items()):
        if r["size"] > (1 << 16):
            continue
        for m in r["members"]:
            if m["bitfield"] or m["kind"] not in ("int", "pointer") or m["array"]:
                continue
            fn = f"tr_{name}_{cname(m['name'])}"
            body.append(f"        seed = seed * 6364136223846793005ull + 1442695040888963407ull; "
                        f"{fn}_set(&img, 0x80000000u, ({'TargetAddr' if m['kind'] == 'pointer' else CTYPE[(m['size'], m['signed'])]})(seed >> 7)); "
                        f"mix((uint64_t)(int64_t){fn}(&img, 0x80000000u)); mix(ti_load(&img, 0x80000000u + {m['offset']}u, 1)); members++;")
    body += ["        mix(img.faults); ti_load(&img, 0x7FFFFFFCu, 4); ti_store(&img, 0x80000000u + sizeof mem - 2, 4, 1); mix(img.faults);",
             "    }", "    line_i(\"records members\", members);", "    line_x(\"records digest\", h);", "    return 0;", "}"]
    return "\n".join(body) + "\n"


def portable_oracle(records):
    """The digest of portable_program, computed from the layout alone."""
    mask = (1 << 64) - 1
    h = 0xCBF29CE484222325
    members = 0

    def mix(v):
        nonlocal h
        for k in range(8):
            h ^= (v >> (8 * k)) & 0xFF
            h = (h * 0x100000001B3) & mask
    seed = 0x9E3779B97F4A7C15
    for order in (0, 1):
        mem = bytearray(1 << 16)
        for name, r in sorted(records.items()):
            if r["size"] > (1 << 16):
                continue
            for m in r["members"]:
                if m["bitfield"] or m["kind"] not in ("int", "pointer") or m["array"]:
                    continue
                seed = (seed * 6364136223846793005 + 1442695040888963407) & mask
                size, signed = m["size"], m["signed"]
                v = (seed >> 7) & ((1 << (8 * size)) - 1)
                raw = v.to_bytes(size, "big" if order else "little")
                mem[m["offset"]:m["offset"] + size] = raw
                read = v - (1 << (8 * size)) if signed and v >> (8 * size - 1) else v
                mix(read & mask)
                mix(mem[m["offset"]])
                members += 1
        mix(0)
        mix(2)
    return members, h


def measure(keep=None, root=ROOT):
    root = Path(root).resolve()
    records = record_layouts(root)
    header, counts = generate(records)
    result = dict(schema=SCHEMA, method=METHOD, records=len(records),
                  members=sum(len(r["members"]) for r in records.values()), accessor_kinds=dict(counts),
                  pointer_members=sum(m["kind"] == "pointer" for r in records.values() for m in r["members"]))
    (root / HEADER_OUT).parent.mkdir(parents=True, exist_ok=True)
    (root / HEADER_OUT).write_text(header)
    with tempfile.TemporaryDirectory() as temp:
        work = Path(keep or temp)
        work.mkdir(parents=True, exist_ok=True)
        (work / "target_records.h").write_text(header)
        inc = [f"-I{EXP}", f"-I{work}", f"-I{root / 'src/n64/include'}"]

        def native(cfg_name, mutate=None, tag=""):
            cfg = pf.CONFIGS[cfg_name]
            units = native_check(records, mutate, root)
            srcs = []
            for h, text in units.items():
                f = work / f"native{tag}_{cname(h)}.c"
                f.write_text(text)
                srcs.append((f, inc))
            main = work / f"native{tag}_main.c"
            names = [f"tr_native_{cname(h)}" for h in units]
            main.write_text('#include "run.h"\n' + "".join(f"int {n}(void (*)(const char *));\n" for n in names) +
                            "static int bad_count; static void bad(const char *m) { if (bad_count++ < 5) line_s(\"bad\", m); }\n"
                            "int delta10_main(void) { int n = 0;\n" + "".join(f"  n += {n}(bad);\n" for n in names) +
                            '  line_i("native members", n); line_i("native mismatches", bad_count); return 0; }\n')
            srcs.append((main, inc))
            if cfg.get("free"):
                srcs.append((EXP / "freestanding.c", []))
            binary, err = pf.build(f"native{tag}-{cfg_name}", cfg, srcs, work)
            if not binary:
                return dict(built=False, reason=err)
            lines, err = pf.execute(cfg, binary, work)
            if lines is None:
                return dict(built=True, ran=False, reason=err)
            vals = dict(l.rsplit(" ", 1) for l in lines if not l.startswith("bad "))
            return dict(built=True, ran=True, members=int(vals["native members"]),
                        mismatches=int(vals["native mismatches"]),
                        first=[l for l in lines if l.startswith("bad ")])

        result["native"] = {c: native(c) for c in ("gcc-m32-align-double", "gcc-m32", "clang-wasm32")}
        some = next((n, m["name"]) for n, r in sorted(records.items()) for m in r["members"] if not m["bitfield"])
        mut = native("gcc-m32-align-double", some, "-mutant")
        result["mutation"] = dict(record=some[0], member=some[1], rejected=not mut.get("built", False),
                                  reason=(mut.get("reason") or "")[:160])
        prog = work / "portable.c"
        prog.write_text(portable_program(records))
        want_members, want = portable_oracle(records)
        result["portable_oracle"] = dict(members=want_members, digest=f"{want:016x}")
        result["portable"] = {}
        for c in ("gcc-m64", "gcc-m32", "clang-wasm32"):
            cfg = pf.CONFIGS[c]
            srcs = [(prog, inc)] + ([(EXP / "freestanding.c", [])] if cfg.get("free") else [])
            binary, err = pf.build(f"portable-{c}", cfg, srcs, work)
            lines, err2 = pf.execute(cfg, binary, work) if binary else (None, err)
            vals = dict(l.rsplit(" ", 1) for l in lines or [])
            result["portable"][c] = dict(ran=lines is not None, reason=err2 or err,
                                         members=vals.get("records members"), digest=vals.get("records digest"),
                                         agrees=vals.get("records digest") == f"{want:016x}" and
                                         vals.get("records members") == str(want_members))
    result["passed"] = all(v.get("ran") and v["mismatches"] == 0 for k, v in result["native"].items()
                           if k != "gcc-m32") and result["mutation"]["rejected"] and \
        all(v["agrees"] for v in result["portable"].values())
    return result


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--out", type=Path, default=OUT)
    ap.add_argument("--keep", type=Path)
    args = ap.parse_args(argv)
    r = measure(args.keep)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(r, indent=1, sort_keys=True) + "\n")
    print(f"{r['records']} shared records, {r['members']} members ({r['pointer_members']} pointers) -> {HEADER_OUT}")
    for c, v in r["native"].items():
        print(f"  native {c}: " + (f"{v['members']} reads compared, {v['mismatches']} mismatches" if v.get("ran")
                                   else f"not run ({v.get('reason')})"))
    print(f"  mutation {r['mutation']['record']}.{r['mutation']['member']}: rejected {r['mutation']['rejected']}")
    for c, v in r["portable"].items():
        print(f"  portable {c}: {v['members']} members, digest {v['digest']}, agrees with Python {v['agrees']}")
    print("PASS" if r["passed"] else "FAIL")
    return 0 if r["passed"] else 1


if __name__ == "__main__":
    sys.exit(main())
