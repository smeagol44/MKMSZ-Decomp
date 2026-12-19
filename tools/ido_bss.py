"""Place an IDO function's private statics, checking all .bss relocations."""
import re
import struct
from dataclasses import dataclass
from pathlib import Path

from elftools.elf.constants import SH_FLAGS
from elftools.elf.relocation import RelocationSection
from layout import BASE, require

CONFIG = Path("config/ido_bss.tsv")
# Byte, halfword and word loads/stores including the single-precision FPU forms.
WIDTH = {0x20: 1, 0x24: 1, 0x28: 1, 0x21: 2, 0x25: 2, 0x29: 2,
         0x23: 4, 0x2B: 4, 0x31: 4, 0x39: 4}


@dataclass(frozen=True)
class Block:
    start: int
    fields: dict

    @property
    def size(self):
        # IDO rounds each section to 16. Only the listed fields own storage.
        return (max(k + v for k, v in self.fields.items()) + 15) & ~15

    def section(self):
        return f" .bss 0x{self.start:X} (NOLOAD) : SUBALIGN(1) {{ *(.bss) }}"


def parse(lines):
    require(lines and lines[0] == "name\tstart\tlayout", "invalid IDO BSS header")
    result = {}
    occupied = set()
    for line in lines[1:]:
        name, addr, layout = line.split("\t")
        require(re.fullmatch(r"[A-Za-z_]\w*", name) and name not in result
                and re.fullmatch("[0-9A-F]{8}", addr), f"bad IDO BSS entry {line}")
        start = int(addr, 16)
        fields = {}
        items = layout.split(",")
        # An isolated unit can start partway through a word of the
        # original BSS. Only the referenced fields belong to this block.
        prefix = 0
        if re.fullmatch(r"pad[1-3]", items[0]):
            prefix = int(items.pop(0)[-1])
            require(start % 4 == 0 and items, f"bad IDO BSS prefix {line}")
        end = prefix
        for item in items:
            require(re.fullmatch("[0-9A-F]{1,4}:[124]", item), f"bad IDO BSS field {item}")
            offset, width = int(item[:-2], 16), int(item[-1])
            require(end <= offset < 0x8000 and not (start + offset) % width
                    and (fields or offset == prefix), f"bad IDO BSS offset {line}")
            fields[offset] = width
            end = offset + width
        block = Block(start, fields)
        require(0x800B43C0 <= start and start + block.size <= BASE
                and (start + 0x8000) >> 16 == (start + end - 1 + 0x8000) >> 16,
                f"outside supported resident BSS range {line}")
        used = range(start + prefix, start + end)
        require(occupied.isdisjoint(used), f"overlapping IDO BSS {line}")
        occupied.update(used)
        result[name] = block
    return result


def validate_manifest(blocks, rows):
    for name in blocks:
        r, = [row for row in rows if row["name"] == name]
        require(r["compiler"] == "ido" and r["scope"] == "global" and r["status"] == "match"
                and sum(row["unit"] == r["unit"] for row in rows) == 1,
                f"{name}: BSS requires a single matching resident IDO function")


def check_section(elf, block, addr):
    sec = elf.get_section_by_name(".bss")
    require(sec and sec["sh_addr"] == addr and sec["sh_type"] == "SHT_NOBITS"
            and sec["sh_size"] == block.size
            and sec["sh_flags"] == SH_FLAGS.SHF_WRITE | SH_FLAGS.SHF_ALLOC,
            f"unexpected IDO BSS section at {addr:08X}")


def references(elf, block, name):
    """Read the implicit addends of MIPS REL records before ordinary linking."""
    check_section(elf, block, 0)
    sym = elf.get_section_by_name(".symtab")
    index = elf.get_section_index(".bss")
    for s in sym.iter_symbols():
        require(s["st_shndx"] != "SHN_COMMON" and (s["st_shndx"] != index
                or s["st_info"]["type"] == "STT_SECTION" and s["st_value"] == 0),
                f"{name}: expected private BSS only")
    fn, = sym.get_symbol_by_name(name)
    require(fn["st_shndx"] == elf.get_section_index(".text") and fn["st_value"] == 0
            and fn["st_info"]["type"] == "STT_FUNC", f"{name}: expected IDO function")
    text = elf.get_section_by_name(".text").data()
    offsets = set()
    refs = {}
    high = (block.start + 0x8000) >> 16
    has_high = False
    for section in elf.iter_sections():
        if section["sh_size"] and section["sh_flags"] & SH_FLAGS.SHF_ALLOC:
            require(section.name in (".bss", ".text", ".reginfo"), f"{name}: unexpected data")
        if not isinstance(section, RelocationSection):
            continue
        for rel in section.iter_relocations():
            if sym.get_symbol(rel["r_info_sym"])["st_shndx"] != index:
                continue
            site = rel["r_offset"]
            require(section["sh_type"] == "SHT_REL" and section["sh_info"] == fn["st_shndx"]
                    and not site % 4 and site < fn["st_size"] and site not in refs,
                    f"{name}: invalid BSS relocation site")
            word, = struct.unpack_from(">I", text, site)
            op, offset = word >> 26, word & 65535
            if rel["r_info_type"] == 5:  # R_MIPS_HI16
                require(op == 15 and offset == 0, f"{name}: bad BSS high half")
                refs[site] = high
                has_high = True
            else:  # R_MIPS_LO16
                require(rel["r_info_type"] == 6 and op in WIDTH and block.fields.get(offset) == WIDTH[op],
                        f"{name}: unexpected BSS access +{offset:X} (opcode {op:X})")
                refs[site] = (block.start + offset) & 65535
                offsets.add(offset)
    require(offsets == set(block.fields) and has_high, f"{name}: incomplete BSS references")
    return refs


def verify(elf, block, refs):
    check_section(elf, block, block.start)
    text = elf.get_section_by_name(".text").data()
    for site, value in refs.items():
        require(struct.unpack_from(">H", text, site + 2)[0] == value,
                f"misplaced IDO BSS reference at +{site:X}")
