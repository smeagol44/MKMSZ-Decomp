"""Hand-reconstruction workbench for one bounded function.

Diagnostic only. It never edits config/ or src/.

    draft SCOPE START END [--dir D]   m2c draft with the project vocabulary,
                                      restart folding and known symbol labels
    check SCOPE START END FILE [--diff] [--dir D]
                                      compile FILE (GCC O2, project flags),
                                      link at START and diff against the ROM.
                                      Exit 0 exact, 1 code residue, 2 refused
                                      placement (infrastructure), 3 invalid
                                      trial (compile error or refused unit)

Labels for addresses without a project symbol are written to D/links.ld in
the analysis form func_XXXXXXXX / field_XXXXXXXX. They are linkage labels
only, never claims about original names. `check` includes D/links.ld (if
present) and an optional --ld file so a trial can link before the labels
are added to config/symbols.ld or the overlay script.
"""
import argparse
import difflib
import os
import re
import struct
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import native  # noqa: E402
from draft import export  # noqa: E402
from layout import layout, read_rom, rows  # noqa: E402

ROM_ENV = os.getenv("ROM", "baserom.z64")


def region(scope):
    reg, = [r for r in layout()[0] if r.role == "cpu" and r.name == scope]
    return reg


def goal(rom, scope, start, end):
    reg = region(scope)
    return rom[reg.start + start - reg.vma: reg.start + end - reg.vma]


def tables(rom, scope):
    path = Path("build/switches.tsv")
    if not path.exists():
        return []
    reg = region(scope)
    out = []
    for r in rows(path):
        if r["scope"] != scope:
            continue
        base = int(r["table"], 16)
        targets = struct.unpack_from(">" + r["count"] + "I", rom, reg.start + base - reg.vma)
        out.append((int(r["site"], 16), base, targets))
    return out


def draft(args, rom):
    import promote
    from large import annotate
    start, end = args.start, args.end
    name = f"func_{start:08X}"
    folder = Path(args.dir or f"build/workbench/{args.scope}_{start:08X}").resolve()
    folder.mkdir(parents=True, exist_ok=True)
    asm = export(rom, args.scope, start, end - start, name)
    from unlinked import saved_table
    vectors = tables(rom, args.scope)
    annotated = annotate(asm, start, vectors)
    asm = saved_table(asm, start, vectors) if annotated == asm else annotated
    names = promote.symbol_map(args.scope)
    names.pop(start, None)
    symbolic, new_data = promote.rename(asm, args.scope, names)
    vocab, base = promote.vocabulary()
    used = set(re.findall(r"\b[A-Za-z_]\w*\b", symbolic))
    ctx = promote.context_text(vocab, base, used)
    best = None
    for mode, flags in (("ctx", ()), ("ctx_noun", ("--no-unk-inference",))):
        rc, code = promote.m2c_run(args.m2c, symbolic, ctx, folder / mode, flags)
        if rc:
            print(f"{mode}: m2c failed")
            continue
        code = promote.normalize(code)
        decls, body = promote.clean(code, name, vocab, base)
        body = promote.readable(promote.restarts(body))
        typed = promote.unknown_prototypes(decls, body)
        includes = ("action_calls.h", "restart.h") if "RESUME" in body else ("action_calls.h",)
        source = promote.compose(typed if typed is not None else decls, body, includes)
        (folder / f"{mode}.c").write_text(source)
        best = best or source
    for lbl, a in re.findall(r"\b((?:func|field)_([0-9A-F]{8}))\b", best or ""):
        if int(a, 16) not in names and int(a, 16) != start:
            new_data[int(a, 16)] = lbl
    (folder / "links.ld").write_text("".join(f"{l} = 0x{a:08X};\n" for a, l in sorted(new_data.items())))
    (folder / "input.s").write_text(symbolic)
    print(folder / "ctx.c")


def disasm(data, vram):
    from trial import disasm as d
    return d(data, vram)


def check(args, rom):
    start, end = args.start, args.end
    name = args.name or f"func_{start:08X}"
    folder = Path(args.dir or f"build/workbench/{args.scope}_{start:08X}").resolve()
    work = folder / "check"
    work.mkdir(parents=True, exist_ok=True)
    native.OUT = work
    from gcc_data import for_row, verify
    want = goal(rom, args.scope, start, end)
    vectors = for_row(dict(scope=args.scope, start=f"{start:X}", end=f"{end:X}"))
    bodies = dict(native.compile_unit("trial", "-O2", Path(args.file), native.FLAGS, tables=vectors,
                                      unit_flags=("-g",) if args.debug else ()))
    if name not in bodies:
        raise ValueError(f"{name} not emitted; have {sorted(bodies)}")
    row = dict(name=name, start=f"{start:08X}", scope=args.scope)
    others = [r for r in native.records() if r["name"] != name]
    links = native.symbols_for(row, others)
    for extra in [folder / "links.ld"] + ([Path(args.ld)] if args.ld else []):
        if extra.exists():
            known = set(re.findall(r"^\s*(\w+)\s*=", links + Path("config/symbols.ld").read_text(), re.M))
            for line in extra.read_text().splitlines():
                m = re.match(r"\s*(\w+)\s*=", line)
                if m and m[1] not in known:
                    links += line + "\n"
    got = native.link(name, bodies[name], start, links, "-O2", tables=vectors)
    from gcc_data import is_label
    labels = is_label(vectors)
    slots = []
    if labels:
        # Placement and relocation are checked even for a nonmatching trial;
        # slot targets are then compared after aligning the instructions.
        from io import BytesIO
        from elftools.elf.elffile import ELFFile
        import label_vectors
        from label_dispatch import classify_slots, mapping
        obj = ELFFile(BytesIO((work / f"{name}.o").read_bytes()))
        label_vectors.check_vector_object(obj, sum(v.count for v in vectors))
        data = ELFFile(BytesIO((work / f"{name}.elf").read_bytes())).get_section_by_name(".data")
        label_vectors.check(data is not None and data["sh_addr"] == vectors[0].base,
                            "missing or misplaced label vector")
        align, _ = mapping(disasm(want, start), disasm(got, start))
        for v in vectors:
            off = v.base - vectors[0].base
            slots += classify_slots(struct.unpack(f">{v.count}I", label_vectors.stock(rom, v)),
                                    struct.unpack(f">{v.count}I", data.data()[off:off + v.size]),
                                    start, align)
    exact = want == got and all(k == "exact" for *_, k in slots)
    if vectors and exact:
        verify(work / name, start, got, vectors)
    x, y = disasm(want, start), disasm(got, start)
    ops = difflib.SequenceMatcher(None, x, y, autojunk=False)
    edits = sum(max(i2 - i1, j2 - j1) for t, i1, i2, j1, j2 in ops.get_opcodes() if t != "equal")
    words = sum(1 for i in range(max(len(want), len(got)) // 4) if want[4*i:4*i+4] != got[4*i:4*i+4])
    vector = ""
    if labels:
        bad = [s for s in slots if s[3] != "exact"]
        vector = f" vector slots {len(slots)} differing {len(bad)}"
    print(f"{name}: {'EXACT' if exact else 'diff'} len {len(got)}/{len(want)} words {words} edits {edits}{vector}")
    for i, a, b, kind in slots:
        if kind != "exact":
            print(f"    slot {i}: rom {a:08X} c {b:08X} {kind}")
    if args.diff and want != got:
        for line in difflib.unified_diff(x, y, "rom", "c", lineterm="", n=args.context):
            print("   ", line)
    return 0 if exact else 1


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--rom", default=ROM_ENV)
    sub = p.add_subparsers(dest="cmd", required=True)
    a = sub.add_parser("draft")
    a.add_argument("scope")
    a.add_argument("start", type=lambda v: int(v, 16))
    a.add_argument("end", type=lambda v: int(v, 16))
    a.add_argument("--m2c", type=Path, default=Path("../m2c"))
    a.add_argument("--dir")
    c = sub.add_parser("check")
    c.add_argument("scope")
    c.add_argument("start", type=lambda v: int(v, 16))
    c.add_argument("end", type=lambda v: int(v, 16))
    c.add_argument("file")
    c.add_argument("--name")
    c.add_argument("--ld")
    c.add_argument("--dir")
    c.add_argument("--debug", action="store_true", help="pass -g to cc1")
    c.add_argument("--diff", action="store_true")
    c.add_argument("--context", type=int, default=2)
    args = p.parse_args()
    rom = read_rom(args.rom)
    if args.cmd == "draft":
        sys.path.insert(0, str(args.m2c.resolve()))
        draft(args, rom)
    else:
        sys.exit(run_check(args, rom))


# Exit statuses shared with label_dispatch.py (docs/campaigns/delta/delta2.md).
EXACT, RESIDUE, INFRASTRUCTURE, TRIAL = 0, 1, 2, 3


def run_check(args, rom):
    """check() with numeric statuses: a refused placement or an invalid trial
    never exits like a clean placement with code residue."""
    from label_vectors import PlacementError, VectorObjectError
    try:
        return check(args, rom)
    except VectorObjectError as e:
        print(f"TRIAL ERROR: {e}")
        return TRIAL
    except PlacementError as e:
        print(f"INFRASTRUCTURE: {e}")
        return INFRASTRUCTURE
    except subprocess.CalledProcessError as e:
        print(f"TRIAL ERROR: compile or assembly failed: {e}")
        return TRIAL
    except ValueError as e:  # native's or a data rule's refusal of the emitted unit
        print(f"TRIAL ERROR: {e}")
        return TRIAL


if __name__ == "__main__":
    main()
