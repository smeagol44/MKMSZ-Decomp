"""Read-only jump-table evidence for a single native.link diagnostic trial."""

from io import BytesIO

from elftools.elf.constants import SH_FLAGS
from elftools.elf.elffile import ELFFile
from elftools.elf.enums import ENUM_RELOC_TYPE_MIPS as MIPS

from census import switch, transfer, unpack
from layout import require
from sdk_exact import pair


def _trial(path, kind, count):
    elf = ELFFile(BytesIO(path.read_bytes()))
    require(elf["e_type"] == kind and elf["e_machine"] == "EM_MIPS"
            and elf.elfclass == 32 and not elf.little_endian, "unsupported trial ELF")
    ro = elf.get_section_by_name(".rodata")
    require(ro is not None and ro.data_size == 4 * count and ro["sh_flags"] == SH_FLAGS.SHF_ALLOC
            and ro["sh_type"] == "SHT_PROGBITS", "expected exactly one read-only vector")
    return elf, ro


def _relocations(obj, section):
    rel = obj.get_section_by_name(".rel" + section)
    require(rel is not None and rel["sh_type"] == "SHT_REL"
            and rel["sh_info"] == obj.get_section_index(section)
            and rel["sh_link"] == obj.get_section_index(".symtab"), "missing or unsupported REL section")
    symbols = obj.get_section(rel["sh_link"])
    for r in rel.iter_relocations():
        yield r["r_offset"], r["r_info_type"], symbols.get_symbol(r["r_info_sym"])


def trial_table(stem, targets):
    """Return only the trial ELF's table VMA or raise ValueError.

    Pass the common path stem of a successful single-function .o/.elf pair
    and the expected ordered destination PCs. Support one bounded dispatch
    occupying all of .rodata. This establishes no original data placement.
    """
    obj, raw_ro = _trial(stem.with_suffix(".o"), "ET_REL", len(targets))
    image, ro = _trial(stem.with_suffix(".elf"), "ET_EXEC", len(targets))
    text = image.get_section_by_name(".text")
    pc = text["sh_addr"]
    fn, = image.get_section_by_name(".symtab").get_symbol_by_name(stem.name) or ()
    size = fn["st_size"]
    require(fn["st_shndx"] == image.get_section_index(".text") and fn["st_value"] == pc
            and 0 < size <= text.data_size and size % 4 == 0, "trial extent")
    # Use function offsets to avoid the census's address-specific exceptions.
    code = unpack(text.data(), 0, size, 0)
    sites = [i for i, w in code.items() if (flow := transfer(i, w)) and flow[0] == "jr"]
    require(len(sites) == 1, "expected one indirect jump")
    site, = sites
    base = ro["sh_addr"]
    data = {a: t - pc for a, t in unpack(ro.data(), 0, ro.data_size, base).items()}
    require(switch(code, site, data) == (base, [t - pc for t in targets]),
            "dispatch or ordered destinations differ")

    # A linked load and literal words can look identical to a relocated table.
    refs = [(off, kind, sym["st_value"]) for off, kind, sym in _relocations(obj, ".text")
            if sym["st_shndx"] == obj.get_section_index(".rodata")]
    hi, lo = site - 12, site - 4
    require(refs == [(hi, MIPS["R_MIPS_HI16"], 0), (lo, MIPS["R_MIPS_LO16"], 0)],
            "expected one table base relocation pair")
    raw = unpack(obj.get_section_by_name(".text").data(), 0, size, 0)
    require(pair(raw[hi], raw[lo]) == 0, "nonzero table base addend")

    slots = sorted(_relocations(obj, ".rodata"), key=lambda r: r[0])
    require([off for off, _, _ in slots] == list(range(0, ro.data_size, 4)),
            "expected one relocation per slot")
    addends = unpack(raw_ro.data(), 0, ro.data_size, 0)
    for off, kind, sym in slots:
        require(kind == MIPS["R_MIPS_32"] and sym["st_shndx"] == obj.get_section_index(".text")
                and sym["st_value"] + addends[off] == data[base + off],
                "slot does not relocate to expected text destination")
    return base
