"""Trial check for a GCC function that dispatches through a computed goto.

Diagnostic only. It never edits config/ or src/.

    python3 tools/label_dispatch.py ROM SOURCE [--diff] [--dir D]

GCC 2.7.2 always emits a bounds test before a switch vector. A computed goto
through a static array of label addresses does not, and cc1 places that
initialized array in .data, not .rodata. The 80028F3C dispatch has no bounds
test and its 25 destinations sit in resident data, after the input maps.

The check compiles SOURCE with the project's GCC flags, links its .text at the
function start and its .data at the stock vector address, then requires:

* exactly one global function and one local .data object;
* every .data word to be an R_MIPS_32 relocation against local .text;
* the linked vector words to equal the stock words at 8009FA18;
* every .text byte to equal the stock bytes (reported as a word/edit count).

It does not place the vector in the mixed ROM. Production integration needs
a reviewed placement rule in the build, like config/switches.tsv for .rodata.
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
from elftools.elf.enums import ENUM_RELOC_TYPE_MIPS as MIPS  # noqa: E402
from layout import layout, read_rom  # noqa: E402
from unlinked_rodata import _relocations  # noqa: E402

SCOPE, START, END = "global", 0x80028F3C, 0x8002B05C
VECTOR, COUNT = 0x8009FA18, 25
NAME = "func_80028F3C"


def rom_bytes(rom, vma, size):
    for r in layout()[0]:
        if r.vma is not None and r.vma <= vma and vma + size <= r.vma + r.end - r.start \
                and r.role in ("cpu", "binary"):
            if r.role == "cpu" and r.name != SCOPE:
                continue
            return rom[r.start + vma - r.vma: r.start + vma - r.vma + size]
    raise ValueError(f"unmapped {vma:08X}")


def compile_trial(src, work, debug=False, name=NAME):
    work.mkdir(parents=True, exist_ok=True)
    pp, asm, obj = work / "trial.i", work / "trial.s", work / "trial.o"
    native.run("cpp", "-P", "-undef", "-nostdinc", "-Isrc", src, "-o", pp)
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
    elf = ELFFile(BytesIO(obj.read_bytes()))
    data = elf.get_section_by_name(".data")
    text_index = elf.get_section_index(".text")
    offsets = []
    for off, kind, sym in _relocations(elf, ".data"):
        if kind != MIPS["R_MIPS_32"] or sym["st_shndx"] != text_index:
            raise SystemExit("label vector slot must relocate to local text")
        offsets.append(off)
    size = 4 * len(offsets)
    if (sorted(offsets) != list(range(0, size, 4)) or data.data_size not in (size, (size + 15) & ~15)
            or any(data.data()[size:])):
        raise SystemExit(f"unexpected .data contents ({data.data_size} bytes, {len(offsets)} slots)")
    for s in elf.iter_sections():
        if s.name not in (".text", ".data", ".reginfo") and s["sh_flags"] & 2 and s.data_size:
            raise SystemExit(f"unexpected allocated section {s.name}")
    return len(offsets)


def link(obj, work, extra=""):
    row = dict(name=NAME, start=f"{START:08X}", scope=SCOPE)
    others = [r for r in native.records() if r["name"] != NAME]
    links = native.symbols_for(row, others) + extra
    ld, elf = work / "trial.ld", work / "trial.elf"
    ld.write_text("INCLUDE config/symbols.ld\n" + links +
                  f"SECTIONS {{ .text 0x{START:X} : SUBALIGN(4) {{ *(.text) }}"
                  f" .data 0x{VECTOR:X} : SUBALIGN(4) {{ *(.data) }} }}\n")
    native.run(native.CROSS + "ld", "-m", "elf32btsmip", "-T", ld, "-o", elf, obj)
    image = ELFFile(BytesIO(elf.read_bytes()))
    sym, = image.get_section_by_name(".symtab").get_symbol_by_name(NAME)
    text = image.get_section_by_name(".text")
    if sym["st_value"] != START or text["sh_addr"] != START:
        raise SystemExit("misaligned function")
    data = image.get_section_by_name(".data")
    if data["sh_addr"] != VECTOR:
        raise SystemExit("misplaced vector")
    return text.data()[:sym["st_size"]], data.data()[:4 * COUNT]


def main():
    p = argparse.ArgumentParser()
    p.add_argument("rom")
    p.add_argument("source")
    p.add_argument("--dir", default="build/label_dispatch")
    p.add_argument("--ld", help="extra linker symbol file")
    p.add_argument("--debug", action="store_true")
    p.add_argument("--diff", action="store_true")
    p.add_argument("--context", type=int, default=2)
    args = p.parse_args()
    rom = read_rom(args.rom)
    work = Path(args.dir).resolve()
    try:
        obj = compile_trial(Path(args.source), work, args.debug)
    except subprocess.CalledProcessError as e:
        raise SystemExit(f"compile failed: {e}")
    slots = check_vector_object(obj)
    extra = Path(args.ld).read_text() if args.ld else ""
    got, vector = link(obj, work, extra)
    want = rom_bytes(rom, START, END - START)
    stock_vector = rom_bytes(rom, VECTOR, 4 * COUNT)
    from trial import disasm
    x, y = disasm(want, START), disasm(got, START)
    ops = difflib.SequenceMatcher(None, x, y, autojunk=False)
    edits = sum(max(i2 - i1, j2 - j1) for t, i1, i2, j1, j2 in ops.get_opcodes() if t != "equal")
    words = sum(1 for i in range(max(len(want), len(got)) // 4) if want[4*i:4*i+4] != got[4*i:4*i+4])
    vwords = sum(1 for i in range(COUNT) if vector[4*i:4*i+4] != stock_vector[4*i:4*i+4]) \
        if slots == COUNT else COUNT
    exact = want == got and vector == stock_vector
    print(f"{NAME}: {'EXACT' if exact else 'diff'} len {len(got)}/{len(want)} words {words} "
          f"edits {edits} vector slots {slots}/{COUNT} differing {vwords}")
    if args.diff and want != got:
        for line in difflib.unified_diff(x, y, "rom", "c", lineterm="", n=args.context):
            print("   ", line)
    if slots == COUNT and vector != stock_vector:
        stock = struct.unpack(f">{COUNT}I", stock_vector)
        mine = struct.unpack(f">{COUNT}I", vector)
        for i, (a, b) in enumerate(zip(stock, mine)):
            if a != b:
                print(f"    slot {i}: rom {a:08X} c {b:08X}")
    return 0 if exact else 1


if __name__ == "__main__":
    sys.exit(main())
