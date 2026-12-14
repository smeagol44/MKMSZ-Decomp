"""Assemble consecutive exact functions together and verify each linked ELF extent."""

from io import BytesIO

from elftools.elf.elffile import ELFFile

import native
from layout import OUT, digest, require


def clusters(rows):
    prev = None
    current = []
    for r in sorted(rows, key=lambda x: (x["scope"], x["start"])):
        if r["status"] != "match" or r["compiler"] != "gcc":
            continue
        if prev and (
            r["scope"] != prev["scope"] or prev["end"] != r["start"] or prev["unit"] != r["unit"]
        ):
            if len(current) >= 2:
                yield current
            current = []
        current.append(r)
        prev = r
    if len(current) >= 2:
        yield current


def verify_units():
    native.OUT.mkdir(parents=True, exist_ok=True)
    rows = native.records()
    folder = OUT / "units"
    folder.mkdir(parents=True, exist_ok=True)
    with open("config/matches.sha256") as f:
        hashes = dict(reversed(line.split()) for line in f)
    lines = ["scope\tstart\tend\tunit\tfunctions"]
    for group in clusters(rows):
        first = group[0]
        base = int(first["start"], 16)
        stem = folder / (first["scope"] + "_" + first["start"])
        asm, obj, ld, elf = (stem.with_suffix(ext) for ext in (".s", ".o", ".ld", ".elf"))
        bodies = dict(native.compile_unit(first["unit"], "-O2"))
        selected = [name for name in bodies if name in {r["name"] for r in group}]
        require(selected == [r["name"] for r in group], "source order differs from ROM")
        asm.write_text(".text\n" + "".join(bodies[n] for n in selected))
        native.run(native.GCC / "as", "-g", "-G", "0", "-mips3", "-o", obj, asm)
        native.fix_info(obj)
        symbols = native.symbols_for(first, [r for r in rows if r not in group])
        ld.write_text(
            "INCLUDE config/symbols.ld\n"
            + symbols
            + f"SECTIONS {{ .text 0x{base:X} : SUBALIGN(4) {{ *(.text) }} }}\n"
        )
        native.run(native.CROSS + "ld", "-m", "elf32btsmip", "-T", ld, "-o", elf, obj)
        image = ELFFile(BytesIO(elf.read_bytes()))
        code = image.get_section_by_name(".text").data()
        for r in group:
            a, b = int(r["start"], 16), int(r["end"], 16)
            (sym,) = image.get_section_by_name(".symtab").get_symbol_by_name(r["name"])
            require(
                sym["st_value"] == a
                and sym["st_size"] == b - a
                and digest(code[a - base : b - base]) == hashes[r["scope"] + "/" + r["name"]],
                r,
            )
        lines.append(
            "\t".join(
                [first["scope"], first["start"], group[-1]["end"], first["unit"], str(len(group))]
            )
        )
    (folder / "groups.tsv").write_text("\n".join(lines) + "\n")
    return len(lines) - 1


if __name__ == "__main__":
    print(verify_units(), "contiguous groups matched")
