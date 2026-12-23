"""Build the maintained assembly separately and verify exact extents."""

from io import BytesIO
from itertools import groupby
from elftools.elf.elffile import ELFFile
from layout import OUT, digest, require, rows
from native import CROSS, run

# Calls from asm/context.s into the resident interrupt helpers.
EXTERNAL = "critical_enter_stub = 0x800008D4; critical_leave_stub = 0x800008DC;\n"


def build_source(source, group):
    obj, link, elf = [OUT / (source + "." + ext) for ext in ("o", "ld", "elf")]
    run(
        CROSS + "as",
        "-EB",
        "-32",
        "-mips3",
        "-G0",
        "--fatal-warnings",
        "-o",
        obj,
        f"asm/{source}.s",
    )
    base = int(group[0]["start"], 16)
    link.write_text(
        EXTERNAL + f"SECTIONS {{ .text 0x{base:X} : SUBALIGN(4) {{ *(.text) }} }}\n"
    )
    run(CROSS + "ld", "-m", "elf32btsmip", "-T", link, "-o", elf, obj)
    e = ELFFile(BytesIO(elf.read_bytes()))
    text = e.get_section_by_name(".text")
    symbols = e.get_section_by_name(".symtab")
    require(text["sh_addr"] == base, f"{source}: misplaced")
    pos = base
    for row in group:
        pc = int(row["start"], 16)
        size = int(row["size"])
        name = row["name"]
        (sym,) = symbols.get_symbol_by_name(name)
        data = text.data()[pc - base : pc - base + size]
        # Only alignment may separate two entries.
        require(
            pos <= pc == sym["st_value"]
            and pc - pos < 16
            and not any(text.data()[pos - base : pc - base])
            and len(data) == size
            and digest(data) == row["sha256"],
            name,
        )
        path = OUT / (name + ".bin")
        path.write_bytes(data)
        yield pc, size, path
        pos = pc + size
    require(not any(text.data()[pos - base :]), f"{source}: tail")


def build_contexts():
    OUT.mkdir(exist_ok=True)
    return {
        ("global", pc): (size, path)
        for source, group in groupby(rows("config/context.tsv"), lambda r: r["source"])
        for pc, size, path in build_source(source, list(group))
    }
