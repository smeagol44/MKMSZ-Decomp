"""Trial check for a GCC function that dispatches through a computed goto.

Diagnostic only. It never edits config/ or src/.

    python3 tools/label_dispatch.py ROM SOURCE [--ld FILE] [--diff] [--dir D]
        [--scope S --start A --end B]

GCC 2.7.2 always emits a bounds test before a switch vector. A computed goto
through a static array of label addresses does not, and cc1 places that
initialized array in .data, not .rodata. The 80028F3C dispatch has no bounds
test and its 25 destinations sit in resident data, after the input maps.

The trial goes through the production path: the reviewed catalog row in
config/label_vectors.tsv (tools/label_vectors.py) supplies the placement, and
native.compile_unit/native.link compile and link the unit exactly as the
mixed build would. The function defaults to the Operation Delta owner.

Results are split so code residue is never mistaken for a broken rule:

* infrastructure (exit 2): the catalog, location or link placement was
  refused (PlacementError). That is a failure of the rule or its row.
* trial (exit 3): the C unit itself was refused before any comparison: a
  compile error, extra or missing data words, a slot that is not a local
  label (VectorObjectError) or one of native's own refusals.
* residue (exit 1): the unit placed and relocated cleanly, but text or
  slot targets differ. Each slot is classed as exact, shifted (its label
  sits in an aligned instruction run, so only earlier code moved it) or
  unaligned (the label is inside a differing run).
* exact (exit 0): text and vector are stock, and label_vectors.verify passed.
"""
import argparse
import difflib
import re
import struct
import subprocess
import sys
from io import BytesIO
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import native  # noqa: E402
from elftools.elf.elffile import ELFFile  # noqa: E402
import label_vectors  # noqa: E402
from layout import read_rom  # noqa: E402

# Default owner: the Operation Delta player dispatch.
SCOPE, START, END = "global", 0x80028F3C, 0x8002B05C
VECTOR, COUNT = 0x8009FA18, 25
NAME = "func_80028F3C"


def compile_trial(src, work, debug=False, name=NAME):
    """Form-only compile used by the synthetic fixtures (no placement)."""
    work.mkdir(parents=True, exist_ok=True)
    pp, asm, obj = work / "trial.i", work / "trial.s", work / "trial.o"
    native.run("cpp", "-P", "-undef", "-nostdinc", "-Isrc/n64/include", "-Isrc", src, "-o", pp)
    args = [native.GCC / "cc1", "-quiet", *native.FLAGS, *(["-g"] if debug else []), "-O2", pp, "-o", asm]
    try:
        native.run(*args)
    except OSError:
        native.run("qemu-i386", *args)
    text = asm.read_text()
    names = re.findall(r"^\s*\.globl\s+(\w+)", text, re.M)
    sections = re.findall(r"^[ \t]*\.(data|rdata|sdata|bss|comm|lcomm|section)\b[^\n]*", text, re.M)
    if names != [name] or sections != ["data"]:
        raise SystemExit(f"expected one function {name} and one .data object, got {names} {sections}")
    native.run(native.GCC / "as", "-g", "-G", "0", "-mips3", "-o", obj, asm)
    native.fix_info(obj)
    return obj


def check_vector_object(obj):
    """Slot count of a compiled object; raises PlacementError on bad data."""
    return label_vectors.check_vector_object(ELFFile(BytesIO(Path(obj).read_bytes())))


def mapping(x, y):
    """ROM instruction index -> C index for every aligned (equal) run."""
    ops = difflib.SequenceMatcher(None, x, y, autojunk=False).get_opcodes()
    out = {}
    for tag, i1, i2, j1, _ in ops:
        if tag == "equal":
            out.update({i: j1 + i - i1 for i in range(i1, i2)})
    edits = sum(max(i2 - i1, j2 - j1) for t, i1, i2, j1, j2 in ops if t != "equal")
    return out, edits


def classify_slots(stock, mine, start, align):
    """exact / shifted / unaligned for each slot of one vector."""
    out = []
    for i, (a, b) in enumerate(zip(stock, mine)):
        ia, jb = (a - start) // 4, (b - start) // 4
        kind = "exact" if a == b else "shifted" if align.get(ia) == jb else "unaligned"
        out.append((i, a, b, kind))
    return out


def run_trial(rom, source, *, scope=SCOPE, start=START, end=END, name=None, ld=None,
              work=Path("build/label_dispatch"), debug=False):
    """Compile, place and compare one trial. Returns a result dict."""
    from trial import disasm
    name = name or f"func_{start:08X}"
    row = dict(scope=scope, start=f"{start:08X}", end=f"{end:08X}", name=name)
    work = Path(work).resolve()
    work.mkdir(parents=True, exist_ok=True)
    old = native.OUT
    native.OUT = work
    try:
        try:
            from gcc_data import for_row, is_label
            vectors = for_row(row)
            label_vectors.check(is_label(vectors), f"no cataloged label vector for {scope} {start:X}")
            bodies = dict(native.compile_unit("trial", "-O2", Path(source), native.FLAGS, tables=vectors,
                                              unit_flags=("-g",) if debug else ()))
            label_vectors.check(name in bodies, f"{name} not emitted; have {sorted(bodies)}")
            others = [r for r in native.records() if r["name"] != name]
            links = native.symbols_for(row, others) + (Path(ld).read_text() if ld else "")
            got = native.link(name, bodies[name], start, links, "-O2", tables=vectors)
            obj = ELFFile(BytesIO((work / f"{name}.o").read_bytes()))
            label_vectors.check_vector_object(obj, sum(v.count for v in vectors))
            image = ELFFile(BytesIO((work / f"{name}.elf").read_bytes()))
            data = image.get_section_by_name(".data")
            label_vectors.check(data is not None and data["sh_addr"] == vectors[0].base,
                                "missing or misplaced label vector")
        except label_vectors.VectorObjectError as e:
            return dict(status="trial", reason=str(e))
        except label_vectors.PlacementError as e:
            return dict(status="infrastructure", reason=str(e))
        except subprocess.CalledProcessError as e:
            return dict(status="trial", reason=f"compile or assembly failed: {e}")
        except ValueError as e:  # native's refusals of the emitted C unit
            return dict(status="trial", reason=str(e))
        want = label_vectors.code_words(rom, scope, start, end)
        want = b"".join(struct.pack(">I", w) for _, w in sorted(want.items()))
        x, y = disasm(want, start), disasm(got, start)
        align, edits = mapping(x, y)
        words = sum(1 for i in range(max(len(want), len(got)) // 4) if want[4*i:4*i+4] != got[4*i:4*i+4])
        slots, base = [], vectors[0].base
        for v in vectors:
            stock = struct.unpack(f">{v.count}I", label_vectors.stock(rom, v))
            off = v.base - base
            mine = struct.unpack(f">{v.count}I", data.data()[off:off + v.size])
            slots.extend(classify_slots(stock, mine, start, align))
        exact = want == got and all(k == "exact" for *_, k in slots)
        if exact:
            try:
                label_vectors.verify(work / name, start, got, vectors)
            except label_vectors.VectorObjectError as e:
                return dict(status="trial", reason=f"exact bytes but verification failed: {e}")
            except label_vectors.PlacementError as e:
                return dict(status="infrastructure", reason=f"exact bytes but verification failed: {e}")
        return dict(status="exact" if exact else "residue", name=name, length=(len(got), len(want)),
                    words=words, edits=edits, slots=slots, x=x, y=y)
    finally:
        native.OUT = old


EXIT = dict(exact=0, residue=1, infrastructure=2, trial=3)


def summary(r):
    if r["status"] == "infrastructure":
        return f"INFRASTRUCTURE: {r['reason']}"
    if r["status"] == "trial":
        return f"TRIAL ERROR: {r['reason']}"
    kinds = {k: sum(1 for *_, s in r["slots"] if s == k) for k in ("exact", "shifted", "unaligned")}
    return (f"{r['name']}: {'EXACT' if r['status'] == 'exact' else 'diff'} "
            f"len {r['length'][0]}/{r['length'][1]} words {r['words']} edits {r['edits']} "
            f"placement ok, vector slots {len(r['slots'])}: exact {kinds['exact']} "
            f"shifted {kinds['shifted']} unaligned {kinds['unaligned']}")


def main():
    p = argparse.ArgumentParser()
    p.add_argument("rom")
    p.add_argument("source")
    p.add_argument("--dir", default="build/label_dispatch")
    p.add_argument("--ld", help="extra linker symbol file")
    p.add_argument("--scope", default=SCOPE)
    p.add_argument("--start", type=lambda v: int(v, 16), default=START)
    p.add_argument("--end", type=lambda v: int(v, 16), default=END)
    p.add_argument("--name")
    p.add_argument("--debug", action="store_true")
    p.add_argument("--diff", action="store_true")
    p.add_argument("--context", type=int, default=2)
    args = p.parse_args()
    rom = read_rom(args.rom)
    r = run_trial(rom, args.source, scope=args.scope, start=args.start, end=args.end, name=args.name,
                  ld=args.ld, work=Path(args.dir), debug=args.debug)
    print(summary(r))
    if r["status"] in ("infrastructure", "trial"):
        return EXIT[r["status"]]
    if args.diff and r["status"] != "exact":
        for line in difflib.unified_diff(r["x"], r["y"], "rom", "c", lineterm="", n=args.context):
            print("   ", line)
    for i, a, b, kind in r["slots"]:
        if kind != "exact":
            print(f"    slot {i}: rom {a:08X} c {b:08X} {kind}")
    return 0 if r["status"] == "exact" else 1


if __name__ == "__main__":
    sys.exit(main())
