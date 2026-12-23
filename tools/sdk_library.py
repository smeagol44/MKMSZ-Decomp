"""Build the game's Nintendo library from a local ultralib checkout and link it.

The objects are compiled or assembled with the pinned tools and joined by one
ordinary linker run. Its only inputs from this repository are the object order
(config/sdk_objects.tsv), four section addresses and the addresses of
uninitialized globals (config/sdk_symbols.tsv). The linked code and data then
have to equal the ROM in every byte, padding included.

    python3 tools/sdk_library.py ROM --ultra ../ultralib
    python3 tools/sdk_library.py ROM --ultra ../ultralib --ablate
    python3 tools/sdk_library.py ROM --ultra ../ultralib --record

SDK code never counts as matching C. Sources and objects stay local.
"""
import argparse
import json
import os
import re
import struct
import subprocess
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from io import BytesIO
from pathlib import Path

from elftools.elf.elffile import ELFFile

import sdk_archive
from frontier import write
from layout import DELTA, OUT, digest, read_rom, require, rows
from native import CROSS, GCC, records
from sdk_revision import REVISION, revise

FOLDER = OUT / "sdk"
SOURCE = "https://github.com/decompals/ultralib"
COMMIT = "e24c836796df4bf520ff8b11a5c9d2cea3a66cbd"
# Start of each section in the original link. Everything inside follows from
# the object order and the 16-byte alignment the assembler gives a section.
SECTIONS = {".text": 0x80088D00, ".data": 0x800A8210, ".rodata": 0x800B3D70, ".bss": 0x800BCE30}
COMMONS = 0x800BF280, 0x802ECE30
DEFINES = ("__GNUC__=2 __mips__ __MIPSEB__ _MIPS_SZLONG=32 __USE_ISOC99 F3DEX_GBI _FINALROM "
           'BUILD_VERSION=VERSION_I BUILD_VERSION_STRING="2.0I"').split()
C_DEFINES = ["_LANGUAGE_C"]
ASM_DEFINES = "_LANGUAGE_ASSEMBLY mips MIPSEB _MIPS_SIM=1 __mips=3 NDEBUG".split()
C_FLAGS = "-G 0 -mgp32 -mfp32 -mips3 -O3".split()
# Labels inside one routine. The CPU-unusable path branches back into the
# exception handler and send_mesg returns through s2.
INNER = {"send_mesg", "handle_CpU"}


def bucket(name):
    """Slot of a symbol in the hash table of the original GNU linker.

    That linker places uninitialized globals in table order, so their
    addresses rise with this number.
    """
    value = 0
    for c in name.encode():
        value = (value + c + (c << 17)) & 0xFFFFFFFF
        value ^= value >> 2
    value = (value + len(name) + (len(name) << 17)) & 0xFFFFFFFF
    return (value ^ value >> 2) % 4051


def ordered(symbols):
    """Names that break the table order. An empty list is what the linker produces."""
    last, wrong = -1, []
    for _, name in sorted(symbols):
        if bucket(name) < last:
            wrong.append(name)
        last = max(last, bucket(name))
    return wrong


def objects():
    result = rows("config/sdk_objects.tsv")
    require(len({r["unit"] for r in result}) == len(result), "duplicate SDK object")
    require(set(REVISION) <= {r["unit"] for r in result}, "revision of an unused SDK unit")
    return result


def source(root, unit):
    found = [p for p in (root / "src" / (unit + e) for e in (".c", ".s")) if p.is_file()]
    require(len(found) == 1, f"{unit}: not in the ultralib checkout")
    return found[0]


def check_source(root):
    """An archive without Git data is accepted. The exact comparison still decides."""
    if (root / ".git").exists():
        head = subprocess.run(["git", "-C", root, "rev-parse", "HEAD"], capture_output=True, text=True)
        require(head.stdout.strip() == COMMIT, f"expected {SOURCE} at {COMMIT}")


def tool(*args, stdin=None, cwd=None):
    env = dict(os.environ, VR4300MUL="ON")
    try:
        done = subprocess.run(args, input=stdin, cwd=cwd, env=env, capture_output=True)
    except OSError as e:
        if e.errno != 8:  # ENOEXEC on kernels without i386 support
            raise
        return tool("qemu-i386", *args, stdin=stdin, cwd=cwd)
    require(done.returncode == 0, f"{Path(args[0]).name}: {done.stderr.decode(errors='replace')[-600:]}")
    return done.stdout


def sort_symbols(path):
    """Put local symbols first, which ELF requires and the period assembler does not do."""
    data = bytearray(path.read_bytes())
    elf = ELFFile(BytesIO(data))
    index = elf.get_section_index(".symtab")
    table = elf.get_section(index)
    entries = [bytes(data[table["sh_offset"] + i:table["sh_offset"] + i + 16]) for i in range(0, table["sh_size"], 16)]
    order = sorted(range(len(entries)), key=lambda i: entries[i][12] >> 4 != 0)
    data[table["sh_offset"]:table["sh_offset"] + table["sh_size"]] = b"".join(entries[i] for i in order)
    new = {old: i for i, old in enumerate(order)}
    for section in elf.iter_sections():
        if section["sh_type"] == "SHT_REL":
            for pos in range(section["sh_offset"] + 4, section["sh_offset"] + section["sh_size"], 8):
                info, = struct.unpack_from(">I", data, pos)
                struct.pack_into(">I", data, pos, new[info >> 8] << 8 | info & 255)
    struct.pack_into(">I", data, elf["e_shoff"] + index * elf["e_shentsize"] + 28,
                     sum(e[12] >> 4 == 0 for e in entries))
    path.write_bytes(data)


def object_path(unit, folder=FOLDER):
    return (folder / unit.replace("/", "_")).resolve().with_suffix(".o")


def compile_object(root, unit, skip=(), folder=FOLDER):
    """One relocatable object. The checkout is read only."""
    path = source(root, unit)
    text = revise(unit, path.read_text(), skip)
    c = path.suffix == ".c"
    include = root / "include"
    # The file name is passed the way the SDK build did, because assertions hold it.
    text = f'#line 1 "{path.name}"\n' + text
    pp = tool("cpp", "-undef", "-P", "-nostdinc", *(() if c else ("-x", "assembler-with-cpp")),
              *("-D" + d for d in DEFINES + (C_DEFINES if c else ASM_DEFINES)),
              "-I", path.parent, "-I", include, "-I", include / "compiler/gcc", "-I", include / "PR", "-",
              stdin=text.encode(), cwd=path.parent)
    obj = object_path(unit, folder)
    asm = obj.with_suffix(".s")
    if c:
        intermediate = obj.with_suffix(".i")
        intermediate.write_bytes(pp)
        tool(GCC / "cc1", "-quiet", "-w", *C_FLAGS, intermediate, "-o", asm)
    else:
        asm.write_bytes(pp)
    tool(GCC / "as", "-G", "0", "-mips3", "-o", obj, asm)
    sort_symbols(obj)
    return obj


def compile_objects(root, units):
    FOLDER.mkdir(parents=True, exist_ok=True)
    with ThreadPoolExecutor(4) as pool:
        return dict(zip(units, pool.map(lambda u: compile_object(root, u), units)))


def link(built, symbols, folder=FOLDER):
    """One linker run over all objects in order. No address is patched afterwards."""
    body = [f"{name} = 0x{address:08X};" for name, address in symbols.items()]
    body.append("SECTIONS {")
    for name, address in SECTIONS.items():
        body.append(f"  {name} 0x{address:08X} : {{")
        body += [f'    "{path}"({name})' for path in built.values()]
        body.append("  }")
    body.append("  /DISCARD/ : { *(.reginfo .note .comment .pdr .mdebug .gnu.attributes .MIPS.abiflags) }\n}")
    script, elf = folder / "library.ld", folder / "library.elf"
    script.write_text("\n".join(body) + "\n")
    tool(CROSS + "ld", "-m", "elf32btsmip", "--no-warn-mismatch", "-T", script,
         "-Map", folder / "library.map", "-o", elf, *built.values())
    return ELFFile(BytesIO(elf.read_bytes()))


def words(data):
    return list(struct.unpack(f">{len(data) // 4}I", data))


def extent(code, start, end):
    """Drop alignment, but keep the delay slot of the last jump.

    After a final call the alignment is still on the nominal return path,
    although osDestroyThread never comes back.
    """
    limit = end
    while end > start and code[end - 1] == 0:
        end -= 1
    require(end > start, "empty SDK routine")
    last = code[end - 1]
    if last >> 26 == 3:
        return limit
    return end + (last >> 26 == 2 or last & 0xFC00003F in (8, 9))


def functions(obj):
    """(offset, size, name) of every routine in one object."""
    elf = ELFFile(BytesIO(obj.read_bytes()))
    index = elf.get_section_index(".text")
    if index is None:
        return []
    code = words(elf.get_section(index).data())
    inside = [s for s in elf.get_section_by_name(".symtab").iter_symbols() if s["st_shndx"] == index]
    typed = [(s["st_value"], s["st_size"], s.name) for s in inside
             if s["st_info"]["type"] == "STT_FUNC" and s["st_size"]]
    if source_is_c(obj):
        return sorted(typed)
    names = sorted((s["st_value"] // 4, s.name) for s in inside
                   if s["st_info"]["bind"] == "STB_GLOBAL" and s.name not in INNER)
    if not any(code):  # parameters.o holds only padding
        return []
    ends = [n for n, _ in names[1:]] + [len(code)]
    return [(4 * a, 4 * (extent(code, a, b) - a), name) for (a, name), b in zip(names, ends)]


def source_is_c(obj):
    return obj.with_suffix(".i").exists()


def commons(built):
    """{name: (size, alignment, defining units, referencing units)}"""
    size, users = {}, defaultdict(set)
    for unit, obj in built.items():
        elf = ELFFile(BytesIO(obj.read_bytes()))
        table = elf.get_section_by_name(".symtab")
        for s in table.iter_symbols():
            if s["st_shndx"] == "SHN_COMMON":
                old = size.get(s.name, (0, 1, ()))
                size[s.name] = (max(old[0], s["st_size"]), max(old[1], s["st_value"]), (*old[2], unit))
        for section in elf.iter_sections():
            if section["sh_type"] == "SHT_REL":
                for r in section.iter_relocations():
                    users[table.get_symbol(r["r_info_sym"]).name].add(unit)
    return {n: (*v, sorted(users[n])) for n, v in size.items()}


def check_globals(table, known):
    """Size, alignment, overlap and linker order of the uninitialized globals."""
    used = {n: v for n, v in known.items() if v[3]}
    require(set(used) == {r["name"] for r in table}, "review SDK globals "
            f"{sorted(set(used) ^ {r['name'] for r in table})}")
    end = COMMONS[0]
    for address, name in sorted((int(r["address"], 16), r["name"]) for r in table):
        size, alignment, *_ = used[name]
        require(address % alignment == 0 and end <= address and address + size <= COMMONS[1],
                f"{name}: impossible address")
        end = address + size
    wrong = ordered((int(r["address"], 16), r["name"]) for r in table)
    require(not wrong, f"globals out of linker order: {wrong}")


class Library:
    """The linked library and what it covers."""

    def __init__(self, root, folder=FOLDER, changed=None):
        """changed holds objects that replace the ones compiled in FOLDER before."""
        check_source(root)
        self.table = objects()
        units = [r["unit"] for r in self.table]
        self.built = {u: changed.get(u, object_path(u)) for u in units} if changed else compile_objects(root, units)
        self.globals = rows("config/sdk_symbols.tsv")
        self.known = commons(self.built)
        check_globals(self.globals, self.known)
        # The 64-bit division behind these four names is maintained assembly.
        division = {r["name"]: int(r["start"], 16) for r in rows("config/context.tsv")
                    if r["source"] == "wide_divide" and r["name"].startswith("__")}
        symbols = {r["name"]: int(r["address"], 16) for r in self.globals} | division
        self.elf = link(self.built, symbols, folder)
        self.sections = {n: (self.elf.get_section_by_name(n)["sh_addr"], self.elf.get_section_by_name(n).data())
                         for n in (".text", ".data", ".rodata")}
        self.starts = self.placed(folder / "library.map")

    def placed(self, path):
        """Start of every non-empty input section, from the linker's own map."""
        units = {str(p): u for u, p in self.built.items()}
        found = {}
        for name, address, size, obj in re.findall(
                r"^ (\.\w+)\s+0x([0-9a-f]+)\s+0x([0-9a-f]+) (\S+)$", path.read_text(), re.M):
            if name in SECTIONS and int(size, 16) and obj in units:
                found[units[obj], name] = int(address, 16) & 0xFFFFFFFF, int(size, 16)
        return found

    def differences(self, rom):
        """{section: addresses of differing words}"""
        result = {}
        for name, (base, data) in self.sections.items():
            goal = rom[base - DELTA:base - DELTA + len(data)]
            result[name] = [base + i for i in range(0, len(data), 4) if data[i:i + 4] != goal[i:i + 4]]
        return result

    def functions(self):
        """Catalog rows for all routines, in address order."""
        base, text = self.sections[".text"]
        result = []
        for unit, obj in self.built.items():
            if (unit, ".text") not in self.starts:
                continue
            start = self.starts[unit, ".text"][0]
            profile = "revised" if unit in REVISION else "stock"
            for offset, size, name in functions(obj):
                pc = start + offset
                code = text[pc - base:pc - base + size]
                result.append(dict(start=f"{pc:08X}", size=str(size), name=name, unit=unit,
                                   profile=profile + ("" if source_is_c(obj) else "+asm"), sha256=digest(code)))
        return sorted(result, key=lambda r: r["start"])


def split(found):
    """Separate the external SDK partition from routines this repository also has in C."""
    local = {r["start"]: r for r in records() if r["scope"] == "global" and r["status"] == "match"}
    external, overlap = [], []
    for r in found:
        own = local.get(r["start"])
        if own is None:
            external.append(r)
            continue
        require(int(own["end"], 16) - int(own["start"], 16) == int(r["size"]), f"extent of {own['name']}")
        overlap.append(r)
    return external, overlap


def summary(library, external, overlap):
    size = lambda found: sum(int(r["size"]) for r in found)
    data = {n: len(d) for n, (_, d) in library.sections.items()}
    return dict(source=SOURCE, commit=COMMIT, objects=len(library.built), revised_units=len(REVISION),
                external_functions=len(external), external_bytes=size(external),
                overlap_functions=len(overlap), overlap_bytes=size(overlap),
                linked_text_bytes=data[".text"], linked_data_bytes=data[".data"],
                linked_rodata_bytes=data[".rodata"], globals=len(library.globals),
                single_reference_globals=sum(len(library.known[r["name"]][3]) == 1 for r in library.globals))


def build(rom, root):
    """Link, compare every byte and check the two catalogs. Raises on any drift."""
    library = Library(root)
    wrong = {n: [f"{a:08X}" for a in v[:8]] for n, v in library.differences(rom).items() if v}
    require(not wrong, f"SDK library differs from the target: {wrong}")
    placed = {u: f"{library.starts[u, '.text'][0]:08X}" if (u, ".text") in library.starts else "-" for u in library.built}
    require(placed == {r["unit"]: r["text"] for r in library.table}, "SDK object moved")
    external, overlap = split(library.functions())
    sdk_archive.check(rom, root, library, external + overlap)
    require(external == rows("config/sdk_external.tsv"), "external SDK verification drift")
    require(overlap == rows("config/sdk_overlap.tsv"), "SDK overlap verification drift")
    recorded = json.loads(Path("config/sdk_library.json").read_text())
    require(recorded == summary(library, external, overlap), "SDK summary drift")
    return library, external, overlap


def ablate(rom, root):
    """Remove one edit at a time. Every one has to change the linked result."""
    require(not any(Library(root).differences(rom).values()), "the full revision has to match first")
    folder = OUT / "sdk_ablate"
    folder.mkdir(exist_ok=True)
    report = []
    for unit, (_, edits) in REVISION.items():
        for i in range(len(edits)):
            try:
                obj = compile_object(root, unit, {(unit, i)}, folder)
                changed = Library(root, folder, {unit: obj}).differences(rom)
                result = sum(map(len, changed.values()))
            except ValueError as e:
                result = "does not build: " + str(e).splitlines()[-1][-80:]
            report.append((unit, i, result))
            print(unit, i, result, flush=True)
    write(OUT / "sdk_ablation.tsv", "unit edit differing_words", report)
    require(all(r[2] for r in report), f"edits without effect: {[r[:2] for r in report if not r[2]]}")


def record(rom, root):
    library = Library(root)
    require(not any(library.differences(rom).values()), "only an exact library can be recorded")
    external, overlap = split(library.functions())
    for name, found in (("external", external), ("overlap", overlap)):
        write(Path(f"config/sdk_{name}.tsv"), "start size name unit profile sha256", [tuple(r.values()) for r in found])
    Path("config/sdk_library.json").write_text(json.dumps(summary(library, external, overlap), indent=2) + "\n")


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    p.add_argument("rom")
    p.add_argument("--ultra", type=Path, default=Path("../ultralib"))
    mode = p.add_mutually_exclusive_group()
    mode.add_argument("--ablate", action="store_true", help="show that every revision edit is needed")
    mode.add_argument("--record", action="store_true", help="rewrite the catalogs after a reviewed change")
    args = p.parse_args()
    target, checkout = read_rom(args.rom), args.ultra.resolve()
    if args.ablate:
        ablate(target, checkout)
    else:
        if args.record:
            record(target, checkout)
        print(json.dumps(summary(*build(target, checkout)), indent=2))
