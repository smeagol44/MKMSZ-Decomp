"""Compile with the period toolchain, then relocate at the stock virtual address."""
import csv
import os
import re
import struct
import subprocess
from io import BytesIO
from pathlib import Path

from elftools.elf.elffile import ELFFile
from layout import layout

OUT = Path("build/c")
CROSS = os.getenv("CROSS", "mips-linux-gnu-")
GCC = Path(os.getenv("MK_GCC", ".toolchain")).resolve()
FLAGS = ["-G", "0", "-mgp32", "-mfp32", "-mips3"]
UNIT_FLAGS = {
    "facing": ["-fno-expensive-optimizations"],
    "special": ["-fno-cse-skip-blocks"],
    "segment_8000_no_skip": ["-fno-cse-skip-blocks"],
    "segment_8005_no_skip": ["-fno-cse-skip-blocks"],
}


def run(*args):
    subprocess.run(args, check=True)


def records():
    with open("config/functions.tsv") as f:
        rows = list(csv.DictReader(f, delimiter="\t"))
    regions = {r.name: r for r in layout()[0] if r.role == "cpu"}
    prev = {k: r.vma for k, r in regions.items()}
    for r in sorted(rows, key=lambda r: r["start"]):
        start, end = (int(r[k], 16) for k in ("start", "end"))
        scope = r["scope"]
        region = regions[scope]
        if not (prev[scope] <= start < end <= region.vma+region.end-region.start and start % 4 == end % 4 == 0
                and r["compiler"] in ("gcc", "ido") and r["status"] in ("match", "nonmatch")):
            raise ValueError(r)
        prev[scope] = end
    if len(set(r["name"] for r in rows)) != len(rows):
        raise ValueError("duplicate C function")
    return rows


def fix_info(obj):
    # gas 2.6 counts section locals but omits FILE and other local symbols.
    data = bytearray(obj.read_bytes())
    elf = ELFFile(BytesIO(data))
    sym = elf.get_section_by_name(".symtab")
    local = [s["st_info"]["bind"] == "STB_LOCAL" for s in sym.iter_symbols()]
    if local != sorted(local, reverse=True):
        raise ValueError("unordered locals")
    index = elf.get_section_index(".symtab")
    pos = elf["e_shoff"] + index * elf["e_shentsize"] + 28
    struct.pack_into(">I", data, pos, sum(local))
    fixed = ELFFile(BytesIO(data))
    for section in elf.iter_sections():
        if section["sh_type"] != "SHT_NULL" and section.data() != fixed.get_section_by_name(section.name).data():
            raise ValueError("ELF section contents changed")
    obj.write_bytes(data)


def compile_unit(unit, opt, src=None, flags=FLAGS, *, tables=()):
    src = src or Path("src") / (unit + ".c")
    pp = OUT / (unit + ".i")
    asm = OUT / (unit + ".s")
    run("cpp", "-P", "-undef", "-nostdinc", "-Isrc", src, "-o", pp)
    args = [GCC / "cc1", "-quiet", *flags, *UNIT_FLAGS.get(unit, ()), opt, pp, "-o", asm]
    try:
        run(*args)
    except OSError as e:
        if e.errno != 8:  # ENOEXEC on kernels without i386 support
            raise
        run("qemu-i386", *args)
    # This cc1 predates -ffunction-sections. Isolate complete emitted functions,
    # including compiler local labels. No instructions are edited.
    text = asm.read_text()
    if re.search(r"^\s*\.(?:data|rdata|section|sdata|comm)\b", text, re.M):
        if tables:
            from switch_data import single_body
            yield single_body(text)
            return
        raise ValueError(f"{unit} requires a data placement rule")
    for body, name in re.findall(
            r"(^[ \t]*\.globl[ \t]+(\w+)\s*\n.*?^[ \t]*\.size[^\n]*\n)", text, re.M | re.S):
        yield name, body


def link(name, body, addr, symbols, opt, group=None, *, tables=()):
    asm, obj, ld, elf = [OUT / (name + ext) for ext in (".s", ".o", ".ld", ".elf")]
    if isinstance(body, Path):
        cc = Path(os.getenv("IDO", ".toolchain/ido/cc")).resolve()
        run(cc, "-c", "-G", "0", "-non_shared", "-mips1", opt, "-nostdinc", body, "-o", obj)
    else:
        asm.write_text(".text\n" + body)
        run(GCC / "as", "-g", "-G", "0", "-mips3", "-o", obj, asm)
        fix_info(obj)
    placement = ""
    if tables:
        from switch_data import section
        placement = section(tables)
    ld.write_text("INCLUDE config/symbols.ld\n" + symbols +
                  f"SECTIONS {{ .text 0x{addr:X} : SUBALIGN(4) {{ *(.text) }}{placement} }}\n")
    run(CROSS + "ld", "-m", "elf32btsmip", "-T", ld, "-o", elf, obj)
    binary = ELFFile(BytesIO(elf.read_bytes()))
    symbols = binary.get_section_by_name(".symtab").get_symbol_by_name(name)
    if not symbols or len(symbols) != 1:
        raise ValueError(f"{name}: missing or ambiguous linked symbol")
    symbol = symbols[0]
    section = binary.get_section_by_name(".text")
    if (not group and symbol["st_value"] != addr) or section["sh_addr"] != addr:
        raise ValueError(f"{name}: misaligned")
    if group:
        # IDO emits a single object. Never trim interior gaps or patch addresses.
        parts = {}
        pos = addr
        symbols = binary.get_section_by_name(".symtab")
        for r in group:
            sym, = symbols.get_symbol_by_name(r["name"])
            r["linked_start"] = f'{sym["st_value"]:08X}'
        # Alternate matrix profiles can reorder functions. Record any drift.
        for r in sorted(group, key=lambda row: row["linked_start"]):
            sym, = symbols.get_symbol_by_name(r["name"])
            end = pos + sym["st_size"]
            if (sym["st_value"] != pos or end <= pos or end > addr + section.data_size
                    or opt == "-O2" and pos != int(r["start"], 16)):
                raise ValueError(f"unexpected IDO unit boundary at {r['name']}")
            parts[r["name"]] = section.data()[pos-addr:end-addr]
            pos = end
        if any(section.data()[pos-addr:]):
            raise ValueError("unexpected IDO unit tail")
        return parts
    size = symbol["st_size"]
    if not size or size > section.data_size or any(section.data()[size:]):
        raise ValueError(f"{name}: unexpected .text outside symbol")
    return section.data()[:size]


def ido_unit(group, rows, opt):
    first = group[0]
    if (any(r["scope"] != first["scope"] or r["status"] != "match" for r in group)
            or any(a["end"] != b["start"] for a,b in zip(group,group[1:]))):
        raise ValueError("joint IDO linking requires contiguous matching functions in one scope")
    symbols = symbols_for(first, [r for r in rows if r not in group])
    return link(first["name"], Path("src") / (first["unit"] + ".c"),
                int(first["start"], 16), symbols, opt, group)


def compile_all(opt="-O2", *, vectors=None, only=None):
    """Keep full symbol visibility even when a diagnostic selects a few functions."""
    from switch_data import for_row, verify
    OUT.mkdir(parents=True, exist_ok=True)
    rows = records()
    functions = {}
    planned = {r["name"]: for_row(r) for r in rows if r["compiler"] == "gcc"}
    units = {r["unit"] for r in rows if only is None or r["name"] in only}
    for unit in sorted(units):
        group = [r for r in rows if r["unit"] == unit]
        if {r["compiler"] for r in group} == {"ido"}:
            if len(group) > 1:
                functions.update(ido_unit(group, rows, opt))
                continue
            entry, = group
            functions[entry["name"]] = Path("src") / (unit + ".c")
            continue
        tables = tuple(t for r in group for t in planned[r["name"]])
        if tables and len(group) != 1:
            raise ValueError(f"{unit} needs an isolated switch unit")
        bodies = dict(compile_unit(unit, opt, tables=tables))
        if set(bodies) != {r["name"] for r in rows if r["unit"] == unit}:
            raise ValueError(f"unexpected functions in {unit}: {bodies.keys()}")
        functions.update(bodies)
    for r in rows:
        name = r["name"]
        if only is not None and name not in only:
            continue
        body = functions[name]
        tables = planned.get(name, ())
        addr = int(r["start"], 16)
        code = body if isinstance(body, bytes) else link(
            name, body, addr, symbols_for(r, rows), opt, tables=tables)
        if tables and opt == "-O2" and r["status"] == "match":
            checked = verify(OUT / name, addr, code, tables)
            if vectors is not None:
                vectors.extend(checked)
        yield r, code


def symbols_for(r, rows):
    symbols = "".join(f"{x['name']} = 0x{x['start']};\n" for x in rows
                      if x != r and x["scope"] in ("global", r["scope"]))
    local = Path("config") / (r["scope"]+".ld")
    if local.exists():
        symbols += f"INCLUDE {local}\n"
    return symbols
