"""Compile with the period toolchain, then relocate at the stock virtual address."""
import csv
import os
import re
import struct
import subprocess
from dataclasses import dataclass
from io import BytesIO
from pathlib import Path

from source_tree import source as unit_source

from elftools.elf.constants import SH_FLAGS
from elftools.elf.elffile import ELFFile
import ido_bss
from layout import layout, rows as read_rows

OUT = Path("build/c")
CROSS = os.getenv("CROSS", "mips-linux-gnu-")
GCC = Path(os.getenv("MK_GCC", ".toolchain")).resolve()
FLAGS = ["-G", "0", "-mgp32", "-mfp32", "-mips3"]
# Selects the stock form of TARGET_SHIFT_COUNT in target_access.h.
BARE_SHIFTS = "-DTARGET_BARE_SHIFTS"
UNIT_FLAGS = {
    "actor_face_opponent": ["-fno-expensive-optimizations"],
    "player_floor_test": ["-fno-cse-skip-blocks"],
    "shinnok_amulet": ["-fno-cse-skip-blocks"],
    "temple_map": ["-fno-cse-skip-blocks"],
    "enemy_act_pursue_with_jump": ["-fno-cse-skip-blocks"],
    "actor_scale_channels": ["-fno-cse-skip-blocks"],
}
DEBUG_UNITS = Path("config/gcc_debug_units.tsv")
DEBUG_SWITCHES = True
IDO_MUL_CONFIG = Path("config/ido_r4300_mul.tsv")
IDO_BSS = ido_bss.parse((Path(__file__).resolve().parents[1] / ido_bss.CONFIG).read_text().splitlines())
for entry in read_rows(Path(__file__).resolve().parents[1] / DEBUG_UNITS):
    unit = entry["unit"]
    if unit in UNIT_FLAGS or not re.fullmatch(r"\w+", unit):
        raise ValueError(f"invalid or conflicting GCC debug unit: {unit}")
    UNIT_FLAGS[unit] = ["-g"]


def swap_units(lines):
    if not lines or lines[0] != "unit":
        raise ValueError("invalid GCC swap profile header")
    units = set()
    for unit in lines[1:]:
        if not re.fullmatch(r"\w+", unit) or unit in units or unit in UNIT_FLAGS:
            raise ValueError(f"invalid or conflicting GCC swap unit: {unit}")
        units.add(unit)
    return frozenset(units)


SWAP_UNITS = swap_units((Path(__file__).resolve().parents[1] /
                         "config/gcc_swap_units.tsv").read_text().splitlines())


def ido_mul_names(lines):
    if not lines or lines[0] != "name":
        raise ValueError("invalid IDO R4300 multiply profile header")
    names = lines[1:]
    if len(set(names)) != len(names) or any(not re.fullmatch(r"[A-Za-z_]\w*", n) for n in names):
        raise ValueError("invalid IDO R4300 multiply profile")
    return frozenset(names)


IDO_MUL = ido_mul_names((Path(__file__).resolve().parents[1] / IDO_MUL_CONFIG).read_text().splitlines())


@dataclass(frozen=True)
class SwapAssembly:
    """One complete GCC function for the paired assembler with swapping enabled."""
    text: str
    tables: tuple = ()


@dataclass(frozen=True)
class DebugAssembly:
    """Whole cc1 output, including line labels and their section references."""
    text: str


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
    for unit, flags in UNIT_FLAGS.items():
        if "-g" in flags and [r["compiler"] for r in rows if r["unit"] == unit] != ["gcc"]:
            raise ValueError(f"{unit}: debug profile requires one GCC function")
    for name in IDO_MUL:
        ido_bss.single_match(name, rows)
    for unit in SWAP_UNITS:
        if [r["compiler"] for r in rows if r["unit"] == unit] != ["gcc"]:
            raise ValueError(f"{unit}: swap profile requires one GCC function")
    return rows


def check_profile_object(elf, debug, tables):
    # cc1 emits empty data markers even for pure code. Only accept the
    # pinned metadata, optional debug records and reviewed switch vectors.
    allowed = {".text", ".reginfo", ".note", ".comment", ".symtab", ".strtab", ".shstrtab"}
    if debug:
        allowed.update({".line", ".debug", ".debug_srcinfo", ".debug_sfnames",
                        ".debug_pubnames", ".debug_aranges"})
    loadable = {".text", ".reginfo"}
    from gcc_data import is_double, is_label
    if is_label(tables):
        allowed.add(".data")
        loadable.add(".data")
        from label_vectors import check_vector_object
        check_vector_object(elf, sum(t.count for t in tables))
    elif is_double(tables):
        # The pool is not allocated. gcc_data.verify checks its contents.
        allowed.add(".rodata")
    elif tables:
        allowed.add(".rodata")
        loadable.add(".rodata")
        from switch_data import check_vector_object
        check_vector_object(elf)
    for section in elf.iter_sections():
        name = section.name.removeprefix(".rel") if section["sh_type"] == "SHT_REL" else section.name
        allocated = section["sh_flags"] & SH_FLAGS.SHF_ALLOC
        if section["sh_size"] and (name not in allowed or allocated and name not in loadable):
            raise ValueError(f"{section.name} requires a data placement rule")
    if any(s["st_shndx"] == "SHN_COMMON" for s in elf.get_section_by_name(".symtab").iter_symbols()):
        raise ValueError("common symbol requires a data placement rule")


def fix_info(obj, debug=False, *, tables=(), swap=False):
    # gas 2.6 counts section locals but omits FILE and other local symbols.
    data = bytearray(obj.read_bytes())
    elf = ELFFile(BytesIO(data))
    sym = elf.get_section_by_name(".symtab")
    if debug or (swap and tables):
        check_profile_object(elf, debug, tables)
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


def compile_unit(unit, opt, src=None, flags=FLAGS, *, tables=(), unit_flags=None):
    src = src or unit_source(unit)
    pp = OUT / (unit + ".i")
    asm = OUT / (unit + ".s")
    if unit_flags is None:
        unit_flags = UNIT_FLAGS.get(unit, ())
    options = [*flags, *unit_flags]
    swap = unit in SWAP_UNITS
    from gcc_data import is_double, is_label
    labels, doubles = is_label(tables), is_double(tables)
    if swap:
        from switch_data import Table
        if "-g" in options or tables and not labels and not doubles and (
                len(tables) != 1 or not isinstance(tables[0], Table)):
            raise ValueError(f"{unit}: swap profile requires non-debug text with at most one switch")
        for t in tables:
            t.location()
    run("cpp", "-P", "-undef", "-nostdinc", BARE_SHIFTS, "-Isrc/n64/include", "-Isrc", src, "-o", pp)
    args = [GCC / "cc1", "-quiet", *options, opt, pp, "-o", asm]
    try:
        run(*args)
    except OSError as e:
        if e.errno != 8:  # ENOEXEC on kernels without i386 support
            raise
        run("qemu-i386", *args)
    # This cc1 predates -ffunction-sections. Isolate complete emitted functions,
    # including compiler local labels. No instructions are edited.
    text = asm.read_text()
    if "-g" in options:
        names = re.findall(r"^\s*\.ent\s+(\w+)", text, re.M)
        if len(names) != 1:
            raise ValueError(f"{unit}: debug profile requires one GCC function")
        if labels:
            from label_vectors import vector_words
            vector_words(text, sum(t.count for t in tables))
        yield names[0], DebugAssembly(text)
        return
    if re.search(r"^\s*\.(?:data|rdata|section|sdata|comm)\b", text, re.M):
        if tables:
            if labels:
                from label_vectors import single_body
            else:
                from switch_data import single_body
            name, body = single_body(text, sum(t.count for t in tables)) if labels else single_body(text)
            if swap and re.findall(r"^\s*\.ent\s+(\w+)", text, re.M) != [name]:
                raise ValueError(f"{unit}: swap profile requires one GCC function")
            yield name, SwapAssembly(body, tuple(tables)) if swap else body
            return
        raise ValueError(f"{unit} requires a data placement rule")
    if (swap and tables and not doubles) or labels:
        raise ValueError(f"{unit}: missing {'label' if labels else 'switch'} vector")
    # cc1 announces its arithmetic support routines with .globl as well. An
    # undefined symbol is global without it, and it must not name a function.
    defined = set(re.findall(r"^\s*\.ent\s+(\w+)", text, re.M))
    text = re.sub(r"^[ \t]*\.globl[ \t]+(\w+)[ \t]*\n",
                  lambda m: m[0] if m[1] in defined else "", text, flags=re.M)
    functions = re.findall(
            r"(^[ \t]*\.globl[ \t]+(\w+)\s*\n.*?^[ \t]*\.size[^\n]*\n)", text, re.M | re.S)
    if swap and (len(functions) != 1 or len(re.findall(r"^\s*\.ent\s+", text, re.M)) != 1):
        raise ValueError(f"{unit}: swap profile requires one GCC function")
    for body, name in functions:
        yield name, SwapAssembly(body, tuple(tables)) if swap else body


def link(name, body, addr, symbols, opt, group=None, *, tables=(), peer=None):
    asm, obj, ld, elf = [OUT / (name + ext) for ext in (".s", ".o", ".ld", ".elf")]
    debug = isinstance(body, DebugAssembly)
    swap = isinstance(body, SwapAssembly)
    if swap and (group or tuple(tables) != body.tables):
        raise ValueError(f"{name}: swap profile requires one isolated unit with its own data")
    block = IDO_BSS.get(name)
    if block and (not isinstance(body, Path) or group or tables):
        raise ValueError(f"{name}: BSS requires an isolated IDO unit")
    mul = name in IDO_MUL
    if mul and (not isinstance(body, Path) or group or tables):
        raise ValueError(f"{name}: R4300 multiply profile requires a standalone IDO unit")
    if peer is not None:
        if mul != (peer["name"] in IDO_MUL):
            raise ValueError(f"{name}: inconsistent IDO multiply profiles")
        if not block or peer["name"] != block.peer or opt != "-O2":
            raise ValueError(f"{name}: invalid IDO context")
        # Give IDO visibility of the real callee without cloning its source.
        context = OUT / (name + ".context.c")
        callee = unit_source(peer["unit"])
        context.write_text(f'#include "{body.resolve()}"\n#include "{callee.resolve()}"\n')
        body = context
    if isinstance(body, Path):
        cc = Path(os.getenv("IDO", ".toolchain/ido/cc")).resolve()
        asm_flags = ["-Wab,-r4300_mul"] if mul else []
        run(cc, "-c", "-G", "0", "-non_shared", "-mips1", opt, *asm_flags, "-nostdinc", BARE_SHIFTS, "-Isrc/n64/include", body, "-o", obj)
    else:
        text = body.text if swap else body
        asm.write_text(body.text if debug else ".text\n" + text)
        # The paired GNU assembler enables delay-slot swapping unless given -g.
        as_flags = [] if swap else ["-g"]
        run(GCC / "as", *as_flags, "-G", "0", "-mips3", "-o", obj, asm)
        # A swap switch uses the same section and local-slot checks as
        # debug switches, even when comparing alternate optimization levels.
        fix_info(obj, debug, tables=tables, swap=swap)
    placement = " /DISCARD/ : { *(.debug* .line) }" if debug else ""
    if isinstance(body, Path):
        source = ELFFile(BytesIO(obj.read_bytes()))
        if block:
            refs = ido_bss.references(source, block, name)
            placement += block.section()
        elif any(s.name == ".bss" and s["sh_size"] for s in source.iter_sections()):
            raise ValueError(f"{name}: unplaced IDO BSS")
    if tables:
        from gcc_data import section
        placement += section(tables)
    resident = "INCLUDE config/symbols.ld\n"
    if debug or swap:
        # An old absolute call target must not overwrite the function's ELF
        # section index. Only defer the exact same name at the requested VMA.
        script = Path("config/symbols.ld").read_text()
        own = rf"(?m)^[ \t]*{re.escape(name)}[ \t]*=[ \t]*0x{addr:08X};[ \t]*$"
        if re.search(own, script):
            resident = re.sub(own, "", script) + "\n"
    ld.write_text(resident + symbols +
                  f"SECTIONS {{ .text 0x{addr:X} : SUBALIGN(4) {{ *(.text) }}{placement} }}\n")
    run(CROSS + "ld", "-m", "elf32btsmip", "-T", ld, "-o", elf, obj)
    binary = ELFFile(BytesIO(elf.read_bytes()))
    if block:
        ido_bss.verify(binary, block, refs)
    symbols = binary.get_section_by_name(".symtab").get_symbol_by_name(name)
    if not symbols or len(symbols) != 1:
        raise ValueError(f"{name}: missing or ambiguous linked symbol")
    symbol = symbols[0]
    section = binary.get_section_by_name(".text")
    if (debug or swap) and (symbol["st_info"]["bind"] != "STB_GLOBAL"
                  or symbol["st_shndx"] != binary.get_section_index(".text")):
        raise ValueError(f"{name}: expected global text symbol")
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
    if peer is not None:
        return ido_bss.check_peer(source, binary, name, peer)
    size = symbol["st_size"]
    if not size or size > section.data_size or any(section.data()[size:]):
        raise ValueError(f"{name}: unexpected .text outside symbol")
    return section.data()[:size]


def ido_unit(group, rows, opt, *, src=None):
    first = group[0]
    if (any(r["scope"] != first["scope"] or r["status"] != "match" for r in group)
            or any(a["end"] != b["start"] for a,b in zip(group,group[1:]))):
        raise ValueError("joint IDO linking requires contiguous matching functions in one scope")
    symbols = symbols_for(first, [r for r in rows if r not in group])
    return link(first["name"], src or unit_source(first["unit"]),
                int(first["start"], 16), symbols, opt, group)


_PENDING = None   # (function, items) of the pool being forked; see _ordered


def _call(i):
    fn, items = _PENDING
    return fn(items[i])


def _ordered(fn, items, jobs):
    """fn over items, results in input order (Delta XI).

    jobs > 1 forks that many worker processes, since linking spends most of its time
    in Python reading ELF files. Each worker inherits fn and the items, receives only
    an index and returns a picklable result. The first failure in input order is
    raised, as on the serial path. Without fork (Windows) the path stays serial.
    """
    global _PENDING
    if jobs <= 1 or len(items) < 2:
        return [fn(x) for x in items]
    import multiprocessing
    from concurrent.futures import ProcessPoolExecutor
    try:
        context = multiprocessing.get_context("fork")
    except ValueError:
        return [fn(x) for x in items]
    _PENDING = (fn, items)
    try:
        with ProcessPoolExecutor(jobs, mp_context=context) as pool:
            return list(pool.map(_call, range(len(items)), chunksize=4))
    finally:
        _PENDING = None


def compile_all(opt="-O2", *, vectors=None, only=None, sources=None, jobs=1):
    """Keep full symbol visibility even when a diagnostic selects a few functions.

    jobs > 1 compiles the units, then links the functions, in that many processes. Every
    file a unit or a function writes in OUT carries its own unique name (the unit stem
    while compiling, the function name while linking), the two phases do not overlap,
    and the results are yielded in the same order as the serial path. Direct callers
    default to serial. The Makefile passes JOBS for each independent ROM build.
    """
    from gcc_data import for_row, verify
    OUT.mkdir(parents=True, exist_ok=True)
    rows = records()
    ido_bss.validate_manifest(IDO_BSS, rows)
    functions = {}
    planned = {r["name"]: for_row(r) for r in rows if r["compiler"] == "gcc"}
    units = {r["unit"] for r in rows if only is None or r["name"] in only}
    if sources and (only is None or not sources.keys() <= units):
        raise ValueError("source overrides require explicit diagnostic selection")

    def compile_one(unit):
        src = (sources or {}).get(unit)
        group = [r for r in rows if r["unit"] == unit]
        if {r["compiler"] for r in group} == {"ido"}:
            if len(group) > 1:
                parts = ido_unit(group, rows, opt, src=src)
                # A worker's rows are copies: hand the linked starts back with the code.
                return parts, {r["name"]: r["linked_start"] for r in group if "linked_start" in r}
            entry, = group
            return {entry["name"]: src or unit_source(unit)}, {}
        tables = tuple(t for r in group for t in planned[r["name"]])
        if tables and len(group) != 1:
            raise ValueError(f"{unit} needs an isolated GCC data unit")
        bodies = dict(compile_unit(unit, opt, src=src, tables=tables))
        if set(bodies) != {r["name"] for r in rows if r["unit"] == unit}:
            raise ValueError(f"unexpected functions in {unit}: {bodies.keys()}")
        return bodies, {}
    by_name = {r["name"]: r for r in rows}
    for bodies, linked in _ordered(compile_one, sorted(units), jobs):
        functions.update(bodies)
        for name, start in linked.items():
            by_name[name]["linked_start"] = start

    def link_one(r):
        name = r["name"]
        body = functions[name]
        tables = planned.get(name, ())
        addr = int(r["start"], 16)
        block = IDO_BSS.get(name)
        peer = None
        if opt == "-O2" and block and block.peer:
            peer, = [item for item in rows if item["name"] == block.peer]
        return body if isinstance(body, bytes) else link(
            name, body, addr, symbols_for(r, rows), opt, tables=tables, peer=peer)
    selected = [r for r in rows if only is None or r["name"] in only]
    if jobs <= 1:
        linked = (link_one(r) for r in selected)
    else:
        linked = iter(_ordered(link_one, selected, jobs))
    for r, code in zip(selected, linked):
        name = r["name"]
        tables = planned.get(name, ())
        addr = int(r["start"], 16)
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
