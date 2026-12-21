"""Scoped placement for GCC computed-goto label vectors in .data.

A GCC 2.7.2 function that jumps through `goto *vector[i]` over a static,
non-const array of label addresses gets that array in .data, with no bounds
test before the jump. Switch vectors (config/switches.tsv) live in .rodata.
This module is the .data counterpart: a reviewed catalog, the link placement,
object checks for debug and swap profiles, exact-link verification, and an
independent check of every catalog row against the stock N64 executable.

No original vector words are stored here. config/label_vectors.tsv keeps only
the scope, the owning function's extent, the dispatch site, the vector
address, the slot count and a SHA-256 of the stock words.

    python3 tools/label_vectors.py check ROM     # validate the catalog
    python3 tools/label_vectors.py scan ROM      # inventory indexed jumps

Label-vector words are relocated data. They never count as matching code.
"""
import argparse
import struct
import sys
from dataclasses import dataclass
from functools import lru_cache
from io import BytesIO
from pathlib import Path
import re

from elftools.elf.constants import SH_FLAGS
from elftools.elf.elffile import ELFFile
from elftools.elf.enums import ENUM_RELOC_TYPE_MIPS as MIPS

from layout import digest, layout, read_rom
from sdk_exact import pair

CATALOG = Path("config/label_vectors.tsv")
HEADER = ["scope", "start", "end", "site", "vector", "count", "sha256"]
# The resident .data image. Resident .rodata (switch vectors, doubles) starts
# at resident_data_3, so a writable label vector can never be placed there.
RESIDENT_DATA = "resident_data_1"
MAX_SLOTS = 512
# How far before a jr the indexed load and its base may sit.
WINDOW = 12


class PlacementError(ValueError):
    """The reviewed rule refused a catalog row, location or link placement.

    Diagnostics report this as an infrastructure failure, separately from
    anything the trial's C source caused.
    """


class VectorObjectError(PlacementError):
    """The compiled unit's data or relocations do not fit the rule.

    This is caused by the C source (an extra data word, a slot that is not a
    local label, a wrong slot count), not by the placement rule itself.
    """


def check(condition, message):
    if not condition:
        raise PlacementError(message)


def reject(condition, message):
    if not condition:
        raise VectorObjectError(message)


@dataclass(frozen=True)
class LabelVector:
    scope: str
    start: int   # owning function
    end: int
    site: int    # the jr that dispatches through the vector
    base: int    # vector address
    count: int
    sha256: str
    kind = "label_vector"

    @property
    def size(self):
        return 4 * self.count

    def location(self):
        check(1 <= self.count <= MAX_SLOTS, f"invalid label vector count {self.count}")
        check(self.start % 4 == self.end % 4 == self.site % 4 == self.base % 4 == 0
              and self.start <= self.site < self.end, f"invalid label vector site {self.site:X}")
        return data_location(self.scope, self.base, self.size)

    def interval(self):
        return self.base, self.base + self.size


def data_location(scope, base, size):
    """Map a VMA only inside writable data that this scope owns.

    Global code takes resident .data. An overlay takes the data tail directly
    after its own text, as for switch vectors; the tail holds both .rodata and
    .data, so the catalog check against the ROM still decides which words are
    a label vector.
    """
    regions = layout()[0]
    code = [r for r in regions if r.name == scope and r.role == "cpu"]
    check(len(code) == 1, f"unknown code scope {scope}")
    code, = code
    if scope == "global":
        owner, = (r for r in regions if r.name == RESIDENT_DATA)
        offset = base - owner.vma
        check(0 <= offset and offset + size <= owner.end - owner.start,
              f"label vector {base:X} outside resident .data")
        return owner.name, offset
    offset = code.start + base - code.vma
    owner = [r for r in regions if r.start <= offset < r.end]
    check(len(owner) == 1 and owner[0].role == "binary" and owner[0].start == code.end
          and owner[0].name.endswith("_data") and offset + size <= owner[0].end,
          f"label vector {base:X} outside the {scope} data tail")
    return owner[0].name, offset - owner[0].start


def reserved(scope):
    """Data intervals other reviewed rules already rebuild in this scope."""
    import gcc_data
    import switch_data
    out = [(f"switch {t.site:08X}", t.base, t.base + t.size)
           for t in switch_data.catalog() if t.scope == scope]
    out += [(f"double {d.site:08X}", d.base, d.base + d.size)
            for d in gcc_data.doubles() if d.scope == scope]
    if scope == "global":
        import rsp_data
        import selector_data
        out.append(("selector slots", selector_data.BASE, selector_data.BASE + selector_data.SIZE))
        regions = layout()[0]
        for name, (offset, data) in rsp_data.graphics(regions).items():
            region = next(r for r in regions if r.name == name)
            if name == RESIDENT_DATA:
                out.append(("rsp task", region.vma + offset, region.vma + offset + len(data)))
    return out


def overlaps(a, b):
    return a[0] < b[1] and b[0] < a[1]


def validate(vectors):
    seen = []
    for v in vectors:
        v.location()
        for name, lo, hi in reserved(v.scope):
            check(not overlaps(v.interval(), (lo, hi)),
                  f"label vector {v.base:X} overlaps {name}")
        for w in seen:
            if w.scope != v.scope:
                continue
            check(w.site != v.site, f"duplicate label vector site {v.site:X}")
            check(not overlaps(v.interval(), w.interval()),
                  f"overlapping label vectors {w.base:X} and {v.base:X}")
            check(w.start == v.start and w.end == v.end
                  or w.end <= v.start or v.end <= w.start,
                  f"overlapping label vector owners at {v.start:X}")
        seen.append(v)
    owners = {}
    for v in seen:
        owners.setdefault((v.scope, v.start), []).append(v)
    for group in owners.values():
        group.sort(key=lambda v: v.base)
        check(all(a.base + a.size == b.base for a, b in zip(group, group[1:])),
              f"label vectors of {group[0].start:X} must be contiguous (one .data section)")
    return tuple(seen)


def parse(lines):
    check(lines and lines[0].split("\t") == HEADER, "invalid label vector catalog header")
    out = []
    for line in lines[1:]:
        f = line.split("\t")
        check(len(f) == len(HEADER) and re.fullmatch(r"[0-9a-f]{64}", f[6]) and re.fullmatch(r"[1-9]\d*", f[5])
              and all(re.fullmatch(r"[0-9A-F]{8}", x) for x in f[1:5]),
              f"invalid label vector row: {line}")
        out.append(LabelVector(f[0], *(int(x, 16) for x in f[1:5]), int(f[5]), f[6]))
    return validate(out)


@lru_cache(maxsize=1)
def catalog():
    return parse(CATALOG.read_text().splitlines())


def for_row(row):
    """Vectors owned by exactly this function extent, in address order."""
    start, end = int(row["start"], 16), int(row["end"], 16)
    owned = [v for v in catalog() if v.scope == row["scope"] and start <= v.site < end]
    check(all(v.start == start and v.end == end for v in owned),
          f"label vector owner extent differs from {row['scope']} {start:X}-{end:X}")
    return tuple(sorted(owned, key=lambda v: v.base))


def section(vectors):
    check(vectors and all(a.base + a.size == b.base and a.scope == b.scope
                          for a, b in zip(vectors, vectors[1:])),
          "discontiguous label vectors")
    return f" .data 0x{vectors[0].base:X} : SUBALIGN(4) {{ *(.data) }}"


def single_body(text, count=None):
    """One cc1 function whose only data is .data (the label vectors)."""
    names = re.findall(r"^\s*\.globl\s+(\w+)", text, re.M)
    directives = re.findall(r"^[ \t]*\.(?:data|rdata|sdata|bss|comm|lcomm|section)\b[^\n]*", text, re.M)
    reject(len(names) == 1 and directives and all(d.split() == [".data"] for d in directives),
           "expected one GCC function whose only data is label vectors in .data")
    vector_words(text, count)
    return names[0], text


SECTION_SWITCH = re.compile(r"\.(?:text|data|rdata|sdata|bss|section|previous)\b")
DATA_LINE = re.compile(r"(?:\.align\s+\d+|\.type\s+[\w.$]+\s*,\s*@object|\.size\s+[\w.$]+\s*,\s*\d+"
                       r"|[\w.$]+:|\.word\s+(\$L\d+|\.L\d+))")


def vector_words(text, count=None):
    """Count `.word <local label>` lines in cc1's .data blocks.

    gas pads .data to 16 bytes, so trailing zero words of real C data look
    like padding in the object. The assembly is unambiguous: every .data line
    must be alignment, a symbol label or type, or a local-label word. A zero,
    a .space, a .half or a word naming any other symbol is refused.
    """
    words, inside = 0, False
    for raw in text.splitlines():
        line = raw.split("#", 1)[0].strip()
        if not line:
            continue
        if SECTION_SWITCH.match(line):
            inside = line.split() == [".data"]
            continue
        if not inside:
            continue
        m = DATA_LINE.fullmatch(line)
        reject(m is not None, f"unexpected .data line beside the label vector: {line}")
        words += bool(m.group(1))
    reject(words, "no label vector words in .data")
    reject(count is None or words == count, f"expected {count} label slots, got {words}")
    return words


def _relocs(elf, name):
    from unlinked_rodata import _relocations
    try:
        return list(_relocations(elf, name))
    except ValueError as e:
        raise VectorObjectError(f"{name}: {e}") from None


def check_vector_object(elf, count=None):
    """Object-level checks shared by trials, debug and swap profiles.

    Every .data word must be an R_MIPS_32 relocation against local .text
    (a label of this function), padding must be zero, and nothing else may be
    allocated. Returns the slot count.
    """
    data = elf.get_section_by_name(".data")
    reject(data is not None and data["sh_type"] == "SHT_PROGBITS"
           and data["sh_flags"] == SH_FLAGS.SHF_ALLOC | SH_FLAGS.SHF_WRITE,
           "expected writable .data label vector")
    text = elf.get_section_index(".text")
    offsets = []
    for off, kind, sym in _relocs(elf, ".data"):
        # gas 2.6 relocates a local label against the .text section symbol.
        reject(kind == MIPS["R_MIPS_32"] and sym["st_shndx"] == text
               and sym["st_info"]["type"] == "STT_SECTION",
               "label vector slot must relocate to local text")
        offsets.append(off)
    size = 4 * len(offsets)
    reject(size and sorted(offsets) == list(range(0, size, 4))
           and data.data_size in (size, (size + 15) & ~15) and not any(data.data()[size:]),
           f"unexpected .data contents ({data.data_size} bytes, {len(offsets)} slots)")
    reject(count is None or len(offsets) == count, f"expected {count} label slots, got {len(offsets)}")
    for s in elf.iter_sections():
        reject(s.name in (".text", ".data", ".reginfo") or not s["sh_size"]
               or not s["sh_flags"] & SH_FLAGS.SHF_ALLOC,
               f"unexpected allocated section {s.name}")
    symtab = elf.get_section_by_name(".symtab")
    reject(not any(s["st_shndx"] == "SHN_COMMON" for s in symtab.iter_symbols()),
           "common symbol beside a label vector")
    return len(offsets)


def signed(x):
    return (x & 0x7FFF) - (x & 0x8000)


# I-type opcodes that write rt: arithmetic, loads (incl. MIPS III), ll/sc.
IMMEDIATE_WRITES = {8, 9, 10, 11, 12, 13, 14, 15, 24, 25, 26, 27,
                    32, 33, 34, 35, 36, 37, 38, 39, 48, 52, 55, 56, 60}
# Opcodes known to write no general register: branches, stores, FPU memory.
NO_WRITE = {2, 4, 5, 6, 7, 20, 21, 22, 23, 40, 41, 42, 43, 44, 45, 46, 47, 49, 53, 57, 61, 63}
ANY = -1


def dest(x):
    """General register an instruction writes, None, or ANY when unknown.

    Unknown encodings count as writing every register, so the decoder never
    reports a chain across an instruction it does not understand.
    """
    op = x >> 26
    if op == 0:
        return x >> 11 & 31
    if op in IMMEDIATE_WRITES:
        return x >> 16 & 31
    if op == 3:
        return 31
    if op == 1:
        return 31 if x >> 16 & 31 in (16, 17, 18, 19) else None
    if op in (16, 17, 18):
        rs = x >> 21 & 31
        return x >> 16 & 31 if rs in (0, 1, 2) else None if rs in (4, 5, 6, 8) or rs >= 16 else ANY
    if op in NO_WRITE:
        return None
    return ANY


def dispatch(words, site):
    found = chain(words, site)
    return None if found is None else (found["base"], found["bounded"])


def chain(words, site):
    """Find the vector a `jr` loads from: (base, bounded) or None.

    Recognizes the GCC 2.7.2 indexed load in the stock routine,
    `lui at,hi; addu at,at,idx; lw rX,lo(at); jr rX`, and the hoisted form
    `lui b,hi; addiu b,b,lo; ... addu t,b,idx; lw rX,0(t); jr rX`. Each step
    takes the nearest preceding write of its register in a straight-line
    window of WINDOW instructions; branches into the window are not followed.
    `bounded` reports an sltiu/sltu in the window (a programmer's guard).
    """
    w = words.get(site)
    if w is None or w >> 26 or w & 0x3F != 8 or w == 0x03E00008:
        return None
    target = w >> 21 & 31
    window = [(pc, words[pc]) for pc in range(site - 4 * WINDOW, site, 4) if pc in words]

    def writer(reg, before):
        """Last instruction writing reg before pc, if it is the only one."""
        hits = []
        for pc, x in window:
            if pc >= before:
                break
            if reg and dest(x) in (reg, ANY):
                hits.append((pc, x))
        return hits[-1] if hits else None

    load = writer(target, site)
    if load is None or load[1] >> 26 != 35:
        return None
    pcs = {"load": load[0]}
    addr = load[1] >> 21 & 31
    add = writer(addr, load[0])
    if add is None or add[1] >> 26 or add[1] & 0x7FF != 0x21:
        return None
    base = None
    for reg in (add[1] >> 21 & 31, add[1] >> 16 & 31):
        hi = writer(reg, add[0])
        if hi is None:
            continue
        if hi[1] >> 26 == 15:
            base = ((hi[1] & 0xFFFF) << 16) + signed(load[1])
            pcs.update(hi=hi[0], lo=load[0])
        elif hi[1] >> 26 == 9 and hi[1] >> 21 & 31 == reg and signed(load[1]) == 0:
            up = writer(reg, hi[0])
            if up and up[1] >> 26 == 15:
                base = pair(up[1], hi[1])
                pcs.update(hi=up[0], lo=hi[0])
        if base is not None:
            break
    if base is None:
        return None
    # Informational: any sltiu/sltu/slt in the window, related to the index
    # or not. Only the catalog row and the ROM decide what is cataloged.
    bounded = any((x >> 26 == 11) or (x >> 26 == 0 and x & 0x3F in (0x2A, 0x2B)) for _, x in window)
    return dict(base=base & 0xFFFFFFFF, bounded=bounded, pcs=pcs, first=min(pcs.values()))


def unpack(data, base):
    return {base + 4 * i: w for i, (w,) in enumerate(struct.iter_unpack(">I", data))}


def entered(words, found, site):
    """True when a branch or jump in words lands inside the decoded chain."""
    from census import transfer
    for pc, w in words.items():
        t = transfer(pc, w)
        if t and t[1] is not None and found["first"] < t[1] <= site:
            return True
    return False


def verify(stem, addr, code, vectors):
    """Exact-link verification for a function whose vectors are cataloged.

    Requires stock placement, one local relocation per slot that resolves to
    the stock target, padding free of data, HI16/LO16 references that name a
    vector start and sit on the decoded dispatch instructions, no other data
    reference, and the stock dispatch at each site.
    """
    obj = ELFFile(BytesIO(stem.with_suffix(".o").read_bytes()))
    image = ELFFile(BytesIO(stem.with_suffix(".elf").read_bytes()))
    base = vectors[0].base
    size = sum(v.size for v in vectors)
    section(vectors)
    for v in vectors:
        v.location()
        check(v.start == addr and v.end == addr + len(code), "label vector owner differs")
    check_vector_object(obj, size // 4)
    data, raw = image.get_section_by_name(".data"), obj.get_section_by_name(".data")
    check(data is not None and data["sh_addr"] == base, "missing or misplaced label vector")
    slots, addends = unpack(data.data()[:size], base), unpack(raw.data()[:size], 0)
    for off, kind, sym in _relocs(obj, ".data"):
        target = slots[base + off]
        reject(sym["st_value"] + addends[off] == target - addr and addr <= target < addr + len(code),
               "label vector slot must relocate to local text")
    words = unpack(code, addr)
    raw_text = unpack(obj.get_section_by_name(".text").data()[:len(code)], 0)
    refs = [(off, kind) for off, kind, sym in _relocs(obj, ".text")
            if sym["st_shndx"] == obj.get_section_index(".data")]
    reject(refs and all(k in (MIPS["R_MIPS_HI16"], MIPS["R_MIPS_LO16"]) for _, k in refs),
           "label vector needs HI16/LO16 references only")
    # REL order: each HI16 is followed by the LO16 that completes it; a LO16
    # may also reuse the most recent HI16. A biased index such as
    # `goto *v[i - 1]` folds the bias into the addend and is refused here.
    used, pending, last = {}, [], None
    for off, kind in refs:
        if kind == MIPS["R_MIPS_HI16"]:
            pending.append(off)
            continue
        his = pending or ([last] if last is not None else [])
        reject(his, "label vector LO16 without HI16")
        for hi in his:
            offset = pair(raw_text[hi], raw_text[off])
            owner = [v for v in vectors if v.base - base == offset]
            reject(len(owner) == 1, f"label vector reference addend {offset:#x} names no vector")
            used.setdefault(owner[0], set()).add((hi, off))
        last, pending = his[-1], []
    reject(not pending, "unpaired label vector HI16")
    reject(set(used) == set(vectors), "label vector without a text reference")
    result = []
    for v in vectors:
        found = chain(words, v.site)
        reject(found is not None and found["base"] == v.base, f"no dispatch through {v.base:X} at {v.site:X}")
        reject((found["pcs"]["hi"] - addr, found["pcs"]["lo"] - addr) in used[v],
               f"dispatch at {v.site:X} does not use the relocated vector address")
        reject(not entered(words, found, v.site), f"branch into the dispatch chain at {v.site:X}")
        chunk = data.data()[v.base - base:v.base - base + v.size]
        reject(digest(chunk) == v.sha256, f"label vector targets differ at {v.base:X}")
        result.append((v, chunk))
    return result


def stock(rom, v):
    """The stock vector words, read through the reviewed location rule."""
    regions = {r.name: r for r in layout()[0]}
    name, offset = v.location()
    pos = regions[name].start + offset
    return rom[pos:pos + v.size]


def code_words(rom, scope, start, end):
    reg, = [r for r in layout()[0] if r.role == "cpu" and r.name == scope]
    check(reg.vma <= start < end <= reg.vma + reg.end - reg.start, f"{scope} {start:X}-{end:X}")
    return unpack(rom[reg.start + start - reg.vma: reg.start + end - reg.vma], start)


def check_rom(rom, vectors=None):
    """Independent validation of each catalog row against the stock ROM.

    Reports one line per row; raises PlacementError on the first failure.
    """
    out = []
    for v in validate(tuple(vectors)) if vectors is not None else catalog():
        data = stock(rom, v)
        check(digest(data) == v.sha256, f"stock vector digest differs at {v.base:X}")
        words = code_words(rom, v.scope, v.start, v.end)
        found = chain(words, v.site)
        check(found is not None and found["base"] == v.base,
              f"no stock dispatch through {v.base:X} at {v.site:X}")
        check(not entered(words, found, v.site), f"stock branch into the dispatch chain at {v.site:X}")
        found = (found["base"], found["bounded"])
        targets = [w for _, w in sorted(unpack(data, v.base).items())]
        check(all(v.start <= t < v.end and t % 4 == 0 for t in targets),
              f"stock slot outside {v.scope} {v.start:X}-{v.end:X}")
        try:
            after = stock(rom, LabelVector(v.scope, v.start, v.end, v.site, v.base + v.size, 1, ""))
        except PlacementError:
            after = None
        check(after is None or not v.start <= struct.unpack(">I", after)[0] < v.end,
              "vector extent continues")
        out.append(f"{v.scope} {v.site:08X} vector {v.base:08X} slots {v.count} "
                   f"distinct {len(set(targets))} {'bounded' if found[1] else 'unguarded'} ok")
    return out


def scan(rom):
    """Inventory every non-return jr in mapped CPU code.

    Columns: scope, site, owner (C manifest row or '-'), vector, region, kind,
    bounded, slots, status. kind is 'data' for vectors in resident .data
    (label-vector form), 'rodata' for resident .rodata (switch form) and
    'tail' for an overlay's mixed data tail. slots is the cataloged count, or
    for an uncataloged site the run of code addresses from the vector base.
    """
    import native
    import switch_data
    regions = layout()[0]
    by_name = {r.name: r for r in regions}
    switches = {(t.scope, t.site): t for t in switch_data.catalog()}
    labels = {(v.scope, v.site): v for v in catalog()}
    manifest = native.records()
    rows_out = []
    for r in regions:
        if r.role != "cpu":
            continue
        words = unpack(rom[r.start:r.end], r.vma)
        for pc, w in words.items():
            if w >> 26 or w & 0x3F != 8 or w == 0x03E00008:
                continue
            found = dispatch(words, pc)
            owner = next((m for m in manifest if m["scope"] == r.name
                          and int(m["start"], 16) <= pc < int(m["end"], 16)), None)
            row = dict(scope=r.name, site=f"{pc:08X}",
                       owner=f"{owner['name']}:{owner['status']}" if owner else "-")
            if found is None and (r.name, pc) in switches:
                # Cataloged switch whose base register was set outside the
                # window (census HOISTED_TABLES); the switch rule owns it.
                t = switches[r.name, pc]
                rows_out.append(dict(row, vector=f"{t.base:08X}", region=t.location()[0], kind="rodata"
                                     if r.name == "global" else "tail", bounded="yes", slots=str(t.count),
                                     status="switch (hoisted base)"))
                continue
            if found is None:
                rows_out.append(dict(row, vector="-", region="-", kind="register", bounded="-",
                                     slots="-", status="not indexed"))
                continue
            base, bounded = found
            region = kind = "-"
            if r.name == "global":
                for name in (RESIDENT_DATA, "resident_data_3"):
                    g = by_name[name]
                    if g.vma <= base < g.vma + g.end - g.start:
                        region, kind = name, "data" if name == RESIDENT_DATA else "rodata"
            else:
                off = r.start + base - r.vma
                g = next((x for x in regions if x.start <= off < x.end), None)
                if g is not None and g.start == r.end and g.name.endswith("_data"):
                    region, kind = g.name, "tail"
            slots = "-"
            if region != "-":
                g = by_name[region]
                pos = g.start + base - g.vma if r.name == "global" else r.start + base - r.vma
                n = 0
                while pos + 4 * n + 4 <= g.end and n < MAX_SLOTS:
                    t, = struct.unpack_from(">I", rom, pos + 4 * n)
                    if not (t in words and t % 4 == 0):
                        break
                    n += 1
                slots = str(n)
            status = ("label_vector" if (r.name, pc) in labels else
                      "switch" if (r.name, pc) in switches else "uncataloged")
            # A cataloged row states its own count; otherwise report the run of
            # code addresses, which can continue into a neighbouring vector.
            if (r.name, pc) in labels:
                slots = str(labels[r.name, pc].count)
            elif (r.name, pc) in switches:
                slots = str(switches[r.name, pc].count)
            rows_out.append(dict(row, vector=f"{base:08X}", region=region, kind=kind,
                                 bounded="yes" if bounded else "no", slots=slots, status=status))
    return rows_out


def main(argv=None):
    p = argparse.ArgumentParser()
    p.add_argument("cmd", choices=["check", "scan"])
    p.add_argument("rom")
    p.add_argument("--out", type=Path, help="scan: write the inventory TSV here")
    a = p.parse_args(argv)
    rom = read_rom(a.rom)
    if a.cmd == "check":
        print(*check_rom(rom), sep="\n")
        print(f"{len(catalog())} label vectors verified against the stock ROM")
        return 0
    found = scan(rom)
    cols = ["scope", "site", "owner", "vector", "region", "kind", "bounded", "slots", "status"]
    text = "\t".join(cols) + "\n" + "".join("\t".join(r[c] for c in cols) + "\n" for r in found)
    if a.out:
        a.out.parent.mkdir(parents=True, exist_ok=True)
        a.out.write_text(text)
    else:
        sys.stdout.write(text)
    return 0


if __name__ == "__main__":
    sys.path.insert(0, str(Path(__file__).parent))
    sys.exit(main())
