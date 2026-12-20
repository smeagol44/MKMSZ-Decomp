"""Scoped GCC switch placement. No original table words are stored here."""
from dataclasses import dataclass
from functools import lru_cache
from io import BytesIO
from pathlib import Path
import re

from elftools.elf.elffile import ELFFile
from elftools.elf.enums import ENUM_RELOC_TYPE_MIPS as MIPS

from census import switch, transfer, unpack
from layout import OUT, digest, layout, read_rom, require, rows
from sdk_exact import pair
from unlinked_rodata import _relocations


@dataclass(frozen=True)
class Table:
    scope: str
    site: int
    base: int
    count: int
    sha256: str

    @property
    def size(self):
        return 4 * self.count

    def location(self):
        require(1 < self.count <= 512, "invalid switch count")
        return data_location(self.scope, self.site, self.base, self.size)


def data_location(scope, site, base, size):
    """Map a VMA only inside the resident data or this bank's own data tail."""
    regions = layout()[0]
    code, = (r for r in regions if r.name == scope and r.role == 'cpu')
    offset = code.start + base - code.vma
    region, = (r for r in regions if r.start <= offset < r.end)
    require(code.vma <= site < code.vma + code.end - code.start
            and site % 4 == base % 4 == 0
            and region.role == "binary" and offset + size <= region.end
            and (region.name == "resident_data_3" if scope == "global"
                 else region.start == code.end and region.name.endswith("_data")),
            f"invalid GCC data location: {scope} {site:X}")
    return region.name, offset - region.start


@lru_cache(maxsize=1)
def catalog():
    tables = []
    for r in rows("config/switches.tsv"):
        t = Table(r["scope"], int(r["site"], 16), int(r["table"], 16),
                  int(r["count"]), r["sha256"])
        t.location()
        require(all(x.scope != t.scope or (x.site != t.site and
                    (x.base + x.size <= t.base or t.base + t.size <= x.base)) for x in tables),
                "duplicate site or overlapping switch vectors")
        tables.append(t)
    return tuple(tables)


def for_row(row):
    start, end = int(row["start"], 16), int(row["end"], 16)
    return tuple(sorted((t for t in catalog() if t.scope == row["scope"] and start <= t.site < end),
                        key=lambda t: t.base))


def section(tables):
    if not tables:
        return ""
    require(all(a.base + a.size == b.base and a.scope == b.scope
                for a, b in zip(tables, tables[1:])), "discontiguous switch vectors")
    return f" .rodata 0x{tables[0].base:X} : SUBALIGN(4) {{ *(.rodata) }}"


def single_body(text):
    names = re.findall(r"^\s*\.globl\s+(\w+)", text, re.M)
    directives = re.findall(r"^[ \t]*\.(?:data|rdata|sdata|bss|comm|lcomm|section)\b[^\n]*", text, re.M)
    require(len(names) == 1 and directives and
            all(d.split() == [".section", ".rodata"] for d in directives),
            "expected one GCC switch function with only read-only vectors")
    return names[0], text


def check_vector_object(obj):
    """Reject unrelated data before scoring a debug or swap switch trial.

    A nonmatching trial may have different destinations or a different slot
    count. Full verification against the catalog is still required for matches.
    """
    ro = obj.get_section_by_name(".rodata")
    require(ro is not None and ro["sh_flags"] == 2 and ro["sh_type"] == "SHT_PROGBITS",
            "expected read-only switch data")
    offsets = []
    for offset, kind, symbol in _relocations(obj, ".rodata"):
        require(kind == MIPS["R_MIPS_32"] and symbol["st_shndx"] == obj.get_section_index(".text"),
                "switch slot must relocate to local text")
        offsets.append(offset)
    size = 4 * len(offsets)
    require(size and sorted(offsets) == list(range(0, size, 4))
            and ro.data_size in (size, (size + 7) & ~7) and not any(ro.data()[size:]),
            "unexpected data in debug or swap switch object")


def verify(stem, addr, code, tables):
    """Require stock sites and ordered slots, with local relocations at both ends."""
    obj = ELFFile(BytesIO(stem.with_suffix(".o").read_bytes()))
    image = ELFFile(BytesIO(stem.with_suffix(".elf").read_bytes()))
    ro = image.get_section_by_name(".rodata")
    raw_ro = obj.get_section_by_name(".rodata")
    base = tables[0].base
    size = sum(t.size for t in tables)
    require(ro is not None and raw_ro is not None and ro["sh_addr"] == base,
            "missing or misplaced switch data")
    for s in (ro, raw_ro):
        require(s["sh_flags"] == 2 and s["sh_type"] == "SHT_PROGBITS"
                and s.data_size in (size, (size + 7) & ~7) and not any(s.data()[size:]),
                "unexpected data or nonzero switch padding")
    require(all(s.name in (".text", ".rodata", ".reginfo") or not s.data_size
                or not s["sh_flags"] & 2 for s in obj.iter_sections()), "unexpected allocated data")
    words = unpack(code, 0, len(code), addr)
    raw = unpack(obj.get_section_by_name(".text").data(), 0, len(code), addr)
    slots = unpack(ro.data(), 0, size, base)
    addends = unpack(raw_ro.data(), 0, size, 0)
    require({pc for pc, w in words.items() if (f := transfer(pc, w)) and f[0] == "jr"}
            == {t.site for t in tables}, "unexpected dispatch sites")
    offsets = []
    for off, kind, sym in _relocations(obj, ".rodata"):
        require(off in addends and kind == MIPS["R_MIPS_32"]
                and sym["st_shndx"] == obj.get_section_index(".text")
                and sym["st_value"] + addends[off] == slots[base + off] - addr,
                "switch slot must relocate to local text")
        offsets.append(off)
    require(sorted(offsets) == list(addends), "expected one relocation per slot")
    refs = [(addr + off, kind, sym["st_value"]) for off, kind, sym in _relocations(obj, ".text")
            if sym["st_shndx"] == obj.get_section_index(".rodata")]
    result = []
    for t in tables:
        start = t.base - base
        data = ro.data()[start:start + t.size]
        require(digest(data) == t.sha256, f"ordered switch targets differ at {t.base:X}")
        require(switch(words, t.site, slots) == (t.base, list(unpack(data, 0, t.size, 0).values())),
                "invalid bounded dispatch")
        hi, lo = t.site - 12, t.site - 4
        if words[hi] >> 26 != 15:
            # Use the same reviewed hoisted definition as the census.
            from census import HOISTED_TABLES
            hi = HOISTED_TABLES[t.site]
            lo = hi + 4
        for pc, kind in ((hi, "R_MIPS_HI16"), (lo, "R_MIPS_LO16")):
            expected = (pc, MIPS[kind], 0)
            require(expected in refs, "missing switch base relocation")
            refs.remove(expected)
        require(pair(raw[hi], raw[lo]) == start, "incorrect table base addend")
        result.append((t, data))
    require(not refs, "extra switch references")
    return result


def snapshot(rom):
    regions = {r.name: r for r in layout()[0]}
    yield "scope\tsite\ttable\tcount\tsha256"
    for r in rows(OUT / "switches.tsv"):
        # Four bounded synth dispatches have independent resident evidence.
        # Keep the action array, SDK and exception dispatches excluded.
        if r["scope"] == "global" and (r["site"] == "80028FA4" or
                r["site"] >= "80080000" and r["site"] not in {
                    "8008FCA8", "800910B0", "800920A4", "8009254C"}):
            continue
        reg = regions[r["scope"]]
        pos = reg.start + int(r["table"], 16) - reg.vma
        data = rom[pos:pos + 4 * int(r["count"])]
        yield "\t".join([r[k] for k in ("scope", "site", "table", "count")] + [digest(data)])


if __name__ == "__main__":
    import sys
    print(*snapshot(read_rom(sys.argv[1])), sep="\n")
