"""Compare aggregate layouts under the period target compiler and host GCC.

For each named struct or union typedef in src/n64/include/*.h, and each type named by a
layout assertion anywhere in src, emit file-scope arrays whose sizes are a
type's size, alignment and member offsets. Compilers report those sizes in
their `.comm` directives, so nothing is linked or executed:

* target: the pinned GCC 2.7.2 cc1 used for N64 matching (-mips3 -mgp32)
* target_clang: optionally, Clang for big-endian o32 MIPS, a reference that
  needs no pinned toolchain (Delta VIII). With cc1 present, cc1 stays the
  reference and the two are compared.
* host:   GCC -m32 and -m64

The comparison covers sizes, alignment and the offsets of named members.
It cannot see bit-field allocation or byte order, which differ between the
big-endian target and little-endian hosts regardless of offsets. Layout
assertions are neutralized only in a temporary copy so that host probes
can be compiled. Production sources are never modified. See docs/campaigns/delta/delta4.md.
"""

import argparse
from concurrent.futures import ThreadPoolExecutor
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

from pycparser import c_ast as ast, c_parser

from portability_audit import blank

SCHEMA = 1
ASSERT = re.compile(r"\btypedef\s+char\s+(check_\w+)\s*\[")
SIZEOF = re.compile(r"\bsizeof\s*\(\s*([A-Za-z_]\w*)\s*\)\s*==\s*(0[xX][0-9A-Fa-f]+|\d+)")
HOST = ["-std=gnu99", "-ffreestanding", "-nostdinc", "-fcommon", "-w", "-S", "-o", "-"]
TARGET = ["-quiet", "-G", "0", "-mgp32", "-mfp32", "-mips3", "-O2"]


def assertions(root):
    """Every layout assertion: (file, name, condition text, {type: expected size})."""
    found = []
    for path in sorted((root / "src").rglob("*.[ch]")):
        clean = blank(path.read_text(errors="replace"))
        for m in ASSERT.finditer(clean):
            depth, i = 0, m.end() - 1
            for i in range(m.end() - 1, len(clean)):
                depth += {"[": 1, "]": -1}.get(clean[i], 0)
                if depth == 0:
                    break
            cond = " ".join(clean[m.end():i].split())
            found.append(dict(file=str(path.relative_to(root)), name=m[1], condition=cond,
                              line=clean.count("\n", 0, m.start()) + 1,
                              gated="sizeof(void *) != 4" in cond or "sizeof(void*) != 4" in cond,
                              expected={t: int(v, 0) for t, v in SIZEOF.findall(cond)}))
    return found


def neutralize(text):
    """Replace every layout assertion's bound with 1. Keep line numbers."""
    out, pos = [], 0
    for m in ASSERT.finditer(text):
        if m.start() < pos:
            continue
        depth = 0
        for i in range(m.end() - 1, len(text)):
            depth += {"[": 1, "]": -1}.get(text[i], 0)
            if depth == 0:
                break
        out.append(text[pos:m.end()] + "1" + "\n" * text.count("\n", m.end(), i))
        pos = i
    out.append(text[pos:])
    return "".join(out)


def preprocess(src, text, *defines, markers=False):
    return subprocess.run(["cpp", *([] if markers else ["-P"]), "-undef", "-nostdinc", f"-I{src}", *defines, "-"],
                          input=text, capture_output=True, text=True, check=True).stdout


def parse(src, text):
    pp = preprocess(src, text, "-D__inline__=inline", "-D__asm__(...)=", "-D__attribute__(x)=", markers=True)
    pp = re.sub(r"__asm__\s+__volatile__\s*\([^;]*\)", "", pp)
    pp = re.sub(r"\b__volatile__\b", "volatile", pp)
    return c_parser.CParser().parse(pp)


def pointer_bearing(t, typedefs, structs, seen=()):
    if isinstance(t, ast.PtrDecl):
        return True
    if isinstance(t, (ast.TypeDecl, ast.ArrayDecl)):
        return pointer_bearing(t.type, typedefs, structs, seen)
    if isinstance(t, ast.IdentifierType):
        name = t.names[-1]
        return name in typedefs and name not in seen and \
            pointer_bearing(typedefs[name], typedefs, structs, seen + (name,))
    if isinstance(t, (ast.Struct, ast.Union)):
        decls = t.decls if t.decls is not None else structs.get((type(t).__name__, t.name))
        return any(pointer_bearing(d.type, typedefs, structs, seen) for d in decls or ())
    return False


def wide(t, typedefs, seen=()):
    """Members of 8-byte scalar type, whose alignment differs between o32 and i386."""
    if isinstance(t, (ast.TypeDecl, ast.ArrayDecl)):
        return wide(t.type, typedefs, seen)
    if isinstance(t, ast.IdentifierType):
        words = t.names
        if "double" in words or words.count("long") == 2:
            return True
        return words[-1] in typedefs and words[-1] not in seen and \
            wide(typedefs[words[-1]], typedefs, seen + (words[-1],))
    return False


def describe(tree):
    """Named aggregate typedefs with their members, in declaration order."""
    typedefs, structs, aggregates, origins = {}, {}, {}, {}
    for node in tree.ext:
        decl = node.type if isinstance(node, ast.Typedef) else getattr(node, "type", None)
        for t in ([decl.type] if isinstance(node, ast.Typedef) and isinstance(decl, ast.TypeDecl)
                  else [decl] if isinstance(decl, (ast.Struct, ast.Union)) else []):
            if isinstance(t, (ast.Struct, ast.Union)) and t.name and t.decls is not None:
                structs[(type(t).__name__, t.name)] = t.decls
        if isinstance(node, ast.Typedef):
            typedefs[node.name] = node.type
            origins[node.name] = Path(node.coord.file).name if node.coord and node.coord.file else None
    for name, t in typedefs.items():
        inner = t.type if isinstance(t, ast.TypeDecl) else None
        if not isinstance(inner, (ast.Struct, ast.Union)):
            continue
        decls = inner.decls if inner.decls is not None else structs.get((type(inner).__name__, inner.name))
        if decls is None:
            continue
        members = [dict(name=d.name, pointer=pointer_bearing(d.type, typedefs, structs),
                        wide=wide(d.type, typedefs))
                   for d in decls if d.name and d.bitsize is None]
        aggregates[name] = dict(kind=type(inner).__name__.lower(), members=members, origin=origins[name],
                                bitfields=sum(d.bitsize is not None for d in decls),
                                pointer=any(m["pointer"] for m in members) or
                                any(pointer_bearing(d.type, typedefs, structs) for d in decls if not d.name),
                                wide=any(m["wide"] for m in members))
    return aggregates


def probes(names, aggregates, offset):
    lines = []
    for i, name in enumerate(names):
        lines.append(f"char lp_{i}_s[sizeof({name})]; char lp_{i}_a[__alignof__({name})];")
        for j, m in enumerate(aggregates[name]["members"]):
            lines.append(f"char lp_{i}_o{j}[{offset(name, m['name'])} + 1];")
    return "\n".join(lines) + "\n"


def comm(asm):
    # COFF and Mach-O targets prefix C names with an underscore.
    return {m[1]: int(m[2]) for m in re.finditer(r"^\s*\.(?:l?comm)\s+_?(\w+),\s*(\d+)", asm, re.M)}


def run_cc1(cc1, src, text):
    pp = preprocess(src, text)
    with tempfile.TemporaryDirectory() as work:
        i, s = Path(work) / "p.i", Path(work) / "p.s"
        i.write_text(pp)
        args = [str(cc1), *TARGET, str(i), "-o", str(s)]
        try:
            subprocess.run(args, check=True, capture_output=True)
        except OSError as e:
            if e.errno != 8:
                raise
            subprocess.run(["qemu-i386", *args], check=True, capture_output=True)
        return s.read_text()


def run_host(cc, bits, src, text):
    p = subprocess.run([cc, f"-m{bits}", *HOST, f"-I{src}", "-x", "c", "-"], input=text,
                       capture_output=True, text=True)
    if p.returncode:
        raise subprocess.CalledProcessError(p.returncode, cc, p.stdout, p.stderr)
    return p.stdout


CLANG_TARGET = ["-target", "mips-unknown-linux-gnu", "-std=gnu99", "-ffreestanding", "-nostdinc",
                "-fcommon", "-w", "-S", "-o", "-"]


def run_clang_target(clang, src, text, argv=None):
    """Clang's layout for big-endian o32 MIPS, or for the target that argv names (Delta X)."""
    argv = CLANG_TARGET if argv is None else [*argv, *CLANG_TARGET[2:]]
    p = subprocess.run([clang, *argv, f"-I{src}", "-x", "c", "-"], input=text,
                       capture_output=True, text=True)
    if p.returncode:
        raise subprocess.CalledProcessError(p.returncode, clang, p.stdout, p.stderr)
    return p.stdout


def measure(values, names, aggregates):
    out = {}
    for i, name in enumerate(names):
        members = aggregates[name]["members"]
        out[name] = dict(size=values[f"lp_{i}_s"], align=values[f"lp_{i}_a"],
                         offsets=[values[f"lp_{i}_o{j}"] - 1 for j in range(len(members))])
    return out


def hosts_for(root):
    """Units and their quoted includes, to find a prefix under which a header compiles."""
    units = sorted((root / "src").rglob("*.c"))
    includes = {u: re.findall(r'^\s*#\s*include\s+"([^"]+)"', u.read_text(errors="replace"), re.M)
                for u in units}
    return units, includes


def probe(root, cc1=None, cc="gcc", clang_target=None, abis=None):
    """abis: optional {name: clang target arguments}, measured with clang_target (Delta X host ABI matrix)."""
    src_dir = root / "src"
    headers = src_dir / "n64/include" if (src_dir / "n64").is_dir() else src_dir
    found = assertions(root)
    with tempfile.TemporaryDirectory() as temp:
        tmp = Path(temp) / "src"
        # The probes use basenames in #include and in compiler line markers.
        tmp.mkdir()
        for path in src_dir.rglob("*.[ch]"):
            with (tmp / path.name).open("x") as out:
                out.write(neutralize(path.read_text(errors="replace")))
        units, includes = hosts_for(root)
        groups, skipped = {}, []
        for header in sorted(headers.glob("*.h")):
            text = f'#include "{header.name}"\n'
            try:
                run_host(cc, 32, tmp, text)
            except subprocess.CalledProcessError:
                user = next((u for u in units if header.name in includes[u]), None)
                if user is None:
                    skipped.append(str(header.relative_to(root)))
                    continue
                inc = includes[user]
                text = "".join(f'#include "{h}"\n' for h in inc[:inc.index(header.name) + 1])
            groups[str(header.relative_to(root))] = text
        for a in found:
            if a["file"].endswith(".c"):
                # Types and the assertion precede code. Keep only that prefix: function
                # bodies can bind MIPS registers that a host compiler rejects.
                lines = (tmp / Path(a["file"]).name).read_text(errors="replace").split("\n")
                last = max(x["line"] for x in found if x["file"] == a["file"])
                end = next(k for k in range(last - 1, len(lines)) if lines[k].rstrip().endswith(";"))
                groups.setdefault(a["file"], "\n".join(lines[:end + 1]) + "\n")
        results, owners = {}, {}
        for origin, text in groups.items():
            aggregates = describe(parse(tmp, text))
            base = Path(origin).name
            wanted = sorted(n for n in aggregates if aggregates[n]["origin"] in (base, "<stdin>") or
                            any(a["file"] == origin and n in a["expected"] for a in found))
            # Header types once. A unit's own types are scoped to the unit, since a
            # local typedef can reuse a header type's name (Lift, for example).
            wanted = [n for n in wanted if n not in owners or origin.endswith(".c")]
            if not wanted:
                continue
            for n in wanted:
                owners[n] = origin
            host_text = text + probes(wanted, aggregates, lambda t, f: f"__builtin_offsetof({t}, {f})")
            try:
                row = {f"m{b}": measure(comm(run_host(cc, b, tmp, host_text)), wanted, aggregates)
                       for b in (32, 64)}
            except subprocess.CalledProcessError as e:
                raise RuntimeError(f"{origin}: host layout probe failed\n{e.stderr[-2000:]}") from e
            if cc1:
                target_text = text + probes(wanted, aggregates,
                                            lambda t, f: f"((unsigned long)&(({t} *)0)->{f})")
                row["target"] = measure(comm(run_cc1(cc1, tmp, target_text)), wanted, aggregates)
            if clang_target:
                row["target_clang"] = measure(comm(run_clang_target(clang_target, tmp, host_text)),
                                              wanted, aggregates)
                # Delta XI: the ABIs are independent probes of one text; run them together.
                if abis:
                    with ThreadPoolExecutor(min(len(abis), os.cpu_count() or 2)) as pool:
                        outs = list(pool.map(lambda argv: run_clang_target(clang_target, tmp, host_text, argv),
                                             abis.values()))
                    for abi, asm in zip(abis, outs):
                        row[abi] = measure(comm(asm), wanted, aggregates)
            for n in wanted:
                key = n if n not in results else f"{n}@{origin}"
                results[key] = dict(file=origin, name=n, kind=aggregates[n]["kind"],
                                  members=[m["name"] for m in aggregates[n]["members"]],
                                  pointer_members=[m["name"] for m in aggregates[n]["members"] if m["pointer"]],
                                  pointer=aggregates[n]["pointer"], wide=aggregates[n]["wide"],
                                  bitfields=aggregates[n]["bitfields"],
                                  **{abi: v[n] for abi, v in row.items()})
    result = compare(results, found)
    result["summary"]["skipped_headers"] = skipped
    return result


def first_difference(a, b, members):
    if a["size"] != b["size"] and a["offsets"] == b["offsets"]:
        return "<tail>"
    for name, x, y in zip(members, a["offsets"], b["offsets"]):
        if x != y:
            return name
    return None


def compare(results, found):
    present = {abi for r in results.values() for abi in ("target", "target_clang") if abi in r}
    reference = "target" if "target" in present else "target_clang" if present else "m32"
    summary = dict(reference=reference, types=len(results))
    abis = ("m32", "m64", "target_clang") if reference == "target" and "target_clang" in present else ("m32", "m64")
    for abi in abis:
        same = [n for n, r in results.items() if r[abi]["size"] == r[reference]["size"]
                and r[abi]["offsets"] == r[reference]["offsets"] and r[abi]["align"] == r[reference]["align"]]
        summary[abi] = dict(identical=len(same), different=len(results) - len(same))
        for n, r in results.items():
            r[f"{abi}_first_difference"] = first_difference(r[reference], r[abi], r["members"]) \
                if n not in same else None
            if n not in same and r[f"{abi}_first_difference"] is None:
                r[f"{abi}_first_difference"] = "<alignment>"
    summary["pointer_bearing"] = sum(r["pointer"] for r in results.values())
    summary["wide_scalar"] = sum(r["wide"] for r in results.values())
    summary["bitfield_types"] = sum(r["bitfields"] > 0 for r in results.values())
    checked = []
    for a in found:
        for t, size in a["expected"].items():
            r = results.get(f"{t}@{a['file']}") or results.get(t)
            checked.append(dict(assertion=a["name"], file=a["file"], type=t, expected=size, gated=a["gated"],
                                **{abi: (r[abi]["size"] if r and abi in r else None)
                                   for abi in ("target", "target_clang", "m32", "m64")}))
    summary["assertions"] = dict(
        sites=len(found), gated=sum(a["gated"] for a in found),
        sizes=len(checked), unresolved=sum(c[reference] is None for c in checked),
        reference_agrees=sum(c[reference] == c["expected"] for c in checked),
        m64_fails=sum(c["m64"] is not None and c["m64"] != c["expected"] for c in checked),
        m64_fails_ungated=sum(c["m64"] is not None and c["m64"] != c["expected"] and not c["gated"]
                              for c in checked))
    return dict(schema=SCHEMA, summary=summary, assertions=checked, types=results)


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--cc", default="gcc")
    parser.add_argument("--cc1", default=os.path.join(os.getenv("MK_GCC", ".toolchain"), "cc1"),
                        help="pinned GCC 2.7.2 cc1; use --no-target to skip")
    parser.add_argument("--no-target", action="store_true")
    parser.add_argument("--clang-target", nargs="?", const="clang", default=None, metavar="CLANG",
                        help="also measure big-endian o32 MIPS with Clang; the reference without cc1")
    parser.add_argument("-o", "--output", default="build/layout-probe.json")
    args = parser.parse_args()
    root = Path(".")
    if not (root / "src").is_dir():
        parser.error("run at the repository root")
    cc1 = None if args.no_target else Path(args.cc1)
    if cc1 and not cc1.is_file():
        parser.error(f"{cc1} not found: run make setup or pass --no-target")
    clang = shutil.which(args.clang_target) if args.clang_target else None
    if args.clang_target and not clang:
        parser.error(f"{args.clang_target} not found")
    result = probe(root, cc1, args.cc, clang)
    out = Path(args.output)
    out.parent.mkdir(exist_ok=True)
    out.write_text(json.dumps(result, indent=1, sort_keys=True) + "\n")
    s = result["summary"]
    print(f"{s['types']} aggregate types against {s['reference']}: "
          f"-m32 {s['m32']['identical']} identical, {s['m32']['different']} different; "
          f"-m64 {s['m64']['identical']} identical, {s['m64']['different']} different")
    print(f"pointer-bearing {s['pointer_bearing']}, 8-byte scalar members {s['wide_scalar']}, "
          f"with bit fields {s['bitfield_types']}")
    print("assertions:", s["assertions"])
    print(out)


if __name__ == "__main__":
    main()
