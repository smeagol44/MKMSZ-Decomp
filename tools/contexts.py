"""Build the resident scheduler primitives separately and verify exact extents."""

from io import BytesIO
from elftools.elf.elffile import ELFFile
from layout import OUT, digest, require, rows
from native import CROSS, run


def build_contexts():
    OUT.mkdir(exist_ok=True)
    obj, link, elf = [OUT / ("context." + ext) for ext in ("o", "ld", "elf")]
    run(
        CROSS + "as",
        "-EB",
        "-32",
        "-mips3",
        "-G0",
        "--fatal-warnings",
        "-o",
        obj,
        "asm/context.s",
    )
    link.write_text(
        "func_800008D4 = 0x800008D4; func_800008DC = 0x800008DC;\n"
        "SECTIONS { .text 0x8007CA64 : SUBALIGN(4) { *(.text) } }\n"
    )
    run(CROSS + "ld", "-m", "elf32btsmip", "-T", link, "-o", elf, obj)
    e = ELFFile(BytesIO(elf.read_bytes()))
    text = e.get_section_by_name(".text")
    base = text["sh_addr"]
    pos = base
    parts = {}
    for row in rows("config/context.tsv"):
        pc = int(row["start"], 16)
        size = int(row["size"])
        name = row["name"]
        (sym,) = e.get_section_by_name(".symtab").get_symbol_by_name(name)
        data = text.data()[pc - base : pc - base + size]
        require(
            pos == pc == sym["st_value"]
            and len(data) == size
            and digest(data) == row["sha256"],
            name,
        )
        path = OUT / (name + ".bin")
        path.write_bytes(data)
        parts["global", pc] = (size, path)
        pos += size
    require(pos == 0x8007CBBC and not any(text.data()[pos - base :]), "context tail")
    return parts
