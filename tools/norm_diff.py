"""Target-agnostic instruction edit count, a search metric for large trials.

    python3 tools/norm_diff.py ROM ELF [--scope global] [--name func_80028F3C]
        [--start 80028F3C] [--end 8002B05C] [--hunks] [--context 3]

A linked trial that is one word longer early on shifts every later branch
and jump target, so a raw word diff (and the edit count of label_dispatch.py)
reports edits that are only offset drift. This tool disassembles the stock
function and the trial symbol, replaces each branch or jump target with the
index of the instruction it reaches on its own side, drops those indices,
and counts the insert/delete/replace operations of a sequence alignment.
What remains are differences in opcode, register, immediate or order.
Dropping the indices also hides where internal branches go, not only
offsets that drifted: a branch to the wrong label compares equal. Treat the
count as a search metric, not as proof that control flow matches. Only a
zero raw diff proves that. ELF is any linked trial with the symbol
(label_dispatch.py writes one into its --dir).
"""
import argparse
import difflib
import re
import sys
from io import BytesIO
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))

from elftools.elf.elffile import ELFFile  # noqa: E402

from trial import disasm  # noqa: E402


def stock(rom, scope, start, end):
    from layout import layout
    for r in layout()[0]:
        if r.role == "cpu" and r.name == scope and r.vma <= start and end <= r.vma + r.end - r.start:
            return rom[r.start + start - r.vma:r.start + end - r.vma]
    raise SystemExit(f"{scope} {start:08X}-{end:08X} is not in a CPU region")


def trial(elf_path, name):
    elf = ELFFile(BytesIO(Path(elf_path).read_bytes()))
    sym = elf.get_section_by_name(".symtab").get_symbol_by_name(name)
    if not sym:
        raise SystemExit(f"{name} not in {elf_path}")
    sym = sym[0]
    addr = sym["st_value"]
    text = next((s for s in elf.iter_sections()
                 if s["sh_type"] == "SHT_PROGBITS" and s["sh_addr"] <= addr < s["sh_addr"] + s["sh_size"]), None)
    if text is None:
        raise SystemExit(f"{name} at {addr:08X} is not inside a loaded section of {elf_path}")
    off = addr - text["sh_addr"]
    return text.data()[off:off + sym["st_size"]], sym["st_value"]


def normalize(code, vram):
    """Disassembly with targets as instruction indices of the same side."""
    out = []
    for i, line in enumerate(disasm(code, vram)):
        s = line.split("  ", 1)[1]
        s = re.sub(r"\.([+-]\d+)", lambda m: "L%d" % (i + int(m.group(1))), s)
        s = re.sub(r"\b(j|jal) 0x([0-9A-F]{8})",
                   lambda m: f"{m.group(1)} " + (f"L{(int(m.group(2), 16) - vram) // 4}"
                                                 if 0 <= int(m.group(2), 16) - vram < len(code)
                                                 else f"0x{m.group(2)}"), s)
        out.append(re.sub(r"\s*\[delay=\w+\]", "", s).strip())
    return out


def compare(want, want_vram, got, got_vram):
    a, b = normalize(want, want_vram), normalize(got, got_vram)
    strip = lambda line: re.sub(r"L-?\d+", "L", line)  # noqa: E731
    sm = difflib.SequenceMatcher(None, [strip(x) for x in a], [strip(x) for x in b], autojunk=False)
    ops = [o for o in sm.get_opcodes() if o[0] != "equal"]
    return sum(max(i2 - i1, j2 - j1) for _, i1, i2, j1, j2 in ops), ops, a, b


def hunks(ops, a, b, vram, context):
    out = []
    for _, i1, i2, j1, j2 in ops:
        out.append(f"@@ rom {vram + 4 * i1:08X} ({i2 - i1}) trial +{4 * j1:#x} ({j2 - j1})")
        out += [f"    {vram + 4 * k:08X} {a[k]}" for k in range(max(0, i1 - context), i1)]
        out += [f" -  {vram + 4 * k:08X} {a[k]}" for k in range(i1, i2)]
        out += [f" +  {vram + 4 * k:08X} {b[k]}" for k in range(j1, j2)]
        out += [f"    {vram + 4 * k:08X} {a[k]}" for k in range(i2, min(len(a), i2 + context))]
    return out


def main():
    p = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    p.add_argument("rom")
    p.add_argument("elf")
    p.add_argument("--scope", default="global")
    p.add_argument("--name", default="func_80028F3C")
    p.add_argument("--start", type=lambda v: int(v, 16), default=0x80028F3C)
    p.add_argument("--end", type=lambda v: int(v, 16), default=0x8002B05C)
    p.add_argument("--hunks", action="store_true")
    p.add_argument("--context", type=int, default=3)
    args = p.parse_args()
    from layout import read_rom
    want = stock(read_rom(args.rom), args.scope, args.start, args.end)
    got, got_vram = trial(args.elf, args.name)
    edits, ops, a, b = compare(want, args.start, got, got_vram)
    print(f"{args.name}: length {len(got)}/{len(want)} bytes, normalized edits {edits}")
    if args.hunks:
        print("\n".join(hunks(ops, a, b, args.start, args.context)))
    return 0 if edits == 0 and len(got) == len(want) else 1


if __name__ == "__main__":
    sys.exit(main())
