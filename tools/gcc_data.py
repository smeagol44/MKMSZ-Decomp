"""Route reviewed GCC data placements through the same trial and build checks."""
from dataclasses import dataclass
from functools import lru_cache
from io import BytesIO
from struct import unpack_from

from elftools.elf.constants import SH_FLAGS
from elftools.elf.elffile import ELFFile
from elftools.elf.enums import ENUM_RELOC_TYPE_MIPS as MIPS

from layout import digest, require, rows
from sdk_exact import pair
import label_vectors
import switch_data
from unlinked_rodata import _relocations


@dataclass(frozen=True)
class Double:
    scope: str
    site: int  # ldc1, immediately preceded by its lui
    base: int
    sha256: str
    size = 8

    def location(self):
        require(self.base % 8 == 0, "misaligned double")
        return switch_data.data_location(self.scope, self.site, self.base, self.size)


@lru_cache(maxsize=1)
def doubles():
    specs = []
    for row in rows("config/gcc_doubles.tsv"):
        d = Double(row["scope"], int(row["site"], 16), int(row["base"], 16), row["sha256"])
        d.location()
        for other in (*switch_data.catalog(), *specs):
            if d.scope == other.scope:
                require(d.site != other.site and
                        (d.base + d.size <= other.base or other.base + other.size <= d.base),
                        "duplicate site or overlapping GCC data")
        specs.append(d)
    return tuple(specs)


def for_row(row):
    tables = switch_data.for_row(row)
    start, end = int(row["start"], 16), int(row["end"], 16)
    literals = tuple(d for d in doubles() if d.scope == row["scope"] and start <= d.site < end)
    labels = label_vectors.for_row(row)
    literals = tuple(sorted(literals, key=lambda d: d.site))
    require(not literals or not tables, "doubles cannot share a unit with switch vectors")
    # gas appends one pool entry per li.d, in instruction order.
    require(all(a.base + a.size == b.base for a, b in zip(literals, literals[1:])),
            "discontiguous doubles")
    # A function with a .data label vector may not also need .rodata. One
    # data section per isolated unit keeps the placement checks exact.
    label_vectors.check(not labels or not tables and not literals,
                        "label vectors cannot share a unit with switch vectors or doubles")
    return labels or literals or tables


def is_label(specs):
    return bool(specs) and all(isinstance(s, label_vectors.LabelVector) for s in specs)


def is_double(specs):
    return bool(specs) and all(isinstance(s, Double) for s in specs)


def section(specs):
    if is_label(specs):
        return label_vectors.section(specs)
    return switch_data.section(specs)


def verify(stem, addr, code, specs):
    if is_label(specs):
        return label_vectors.verify(stem, addr, code, specs)
    if not is_double(specs):
        return switch_data.verify(stem, addr, code, specs)
    size = sum(d.size for d in specs)
    obj = ELFFile(BytesIO(stem.with_suffix(".o").read_bytes()))
    image = ELFFile(BytesIO(stem.with_suffix(".elf").read_bytes()))
    for elf in (obj, image):
        # gas 2.6 expands li.d into a non-allocated SHF_WRITE section with
        # 16-byte alignment. Only the referenced bytes enter the ROM.
        ro = elf.get_section_by_name(".rodata")
        require(ro is not None and ro["sh_type"] == "SHT_PROGBITS"
                and ro["sh_flags"] == SH_FLAGS.SHF_WRITE and ro.data_size == (size + 15 & -16)
                and not any(ro.data()[size:]), "unexpected double section or padding")
    require(ro["sh_addr"] == specs[0].base, "misplaced double")
    require(all(s.name in (".text", ".reginfo") or not s.data_size
                or not s["sh_flags"] & SH_FLAGS.SHF_ALLOC for s in obj.iter_sections())
            and not any(s["sh_type"] in ("SHT_REL", "SHT_RELA")
                        and s["sh_info"] == obj.get_section_index(".rodata") for s in obj.iter_sections())
            and not any(s["st_shndx"] == "SHN_COMMON" for s in obj.get_section_by_name(".symtab").iter_symbols()),
            "unexpected data in double unit")
    refs = [(off, kind, sym["st_value"]) for off, kind, sym in _relocations(obj, ".text")
            if sym["st_shndx"] == obj.get_section_index(".rodata")]
    require(refs == [ref for d in specs for ref in
                     ((d.site - addr - 4, MIPS["R_MIPS_HI16"], 0), (d.site - addr, MIPS["R_MIPS_LO16"], 0))],
            "expected one double relocation pair" + (" per literal" if len(specs) > 1 else ""))
    raw = obj.get_section_by_name(".text").data()
    values = []
    for d in specs:
        d.location()
        offset, slot = d.site - addr, d.base - specs[0].base
        value = ro.data()[slot:slot + d.size]
        require(digest(value) == d.sha256, "wrong double literal")
        require(4 <= offset <= len(code) - 4, "double reference outside function")
        require(pair(*unpack_from(">II", raw, offset - 4)) == slot, "unexpected double addend")
        hi, lo = unpack_from(">II", code, offset - 4)
        require(hi >> 21 == 15 << 5 and lo >> 26 == 0x35 and (hi >> 16 & 31) == (lo >> 21 & 31)
                and pair(hi, lo) == d.base, "invalid lui/ldc1 reference")
        values.append((d, value))
    return values
