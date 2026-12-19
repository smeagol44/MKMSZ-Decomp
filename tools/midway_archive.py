"""Search private Trilogy procedure extents in stock MKMSZ. No build inputs change."""

import argparse
import hashlib
import re
import struct
import tarfile
from collections import Counter, defaultdict
from dataclasses import dataclass
from io import BytesIO

from elftools.elf.elffile import ELFFile
from gap_audit import NOTES
from layout import BASE, DELTA, layout, read_rom, require, rows
from midway import shape

ARCHIVE = "112fa1859bf540c43f0bb1048ca861aae4d4f2dd4ab01cf202207d3ebda1b393"
KERNEL = "MKTRIL~1/MAKE/MKTRIL~1"
MAP = "MKTRIL~1/MAKE/MAPFILE"
OBJECT = re.compile(r"MKTRIL~1/SEG/GAMECODE/([^/]+\.O)")
MASK = {4: 0x3FFFFFF, 5: 0xFFFF, 6: 0xFFFF}  # R_MIPS_26, HI16, LO16


def inputs(path):
    # Pin before parsing. No filesystem extraction, symlinks or archive commands.
    files = {}
    with open(path, "rb") as f:
        require(hashlib.file_digest(f, "sha256").hexdigest() == ARCHIVE, "Trilogy archive")
        f.seek(0)
        with tarfile.open(fileobj=f, mode="r|gz") as tar:
            for member in tar:
                match = OBJECT.fullmatch(member.name)
                if match or member.name in (KERNEL, MAP):
                    key = match[1] if match else member.name
                    require(member.isfile() and key not in files, "archive member")
                    files[key] = tar.extractfile(member).read()
    return files


def words(data):
    return struct.unpack(f">{len(data) // 4}I", data)


def symbols(elf, section):
    index = elf.get_section_index(section)
    return {
        s.name: s["st_value"]
        for s in elf.get_section_by_name(".symtab").iter_symbols()
        if s["st_shndx"] == index and s["st_info"]["type"] == "STT_FUNC"
    }


def procedures(data, header):
    """ECOFF .mdebug in these big-endian .O files uses absolute file offsets."""
    magic, _, *fields = struct.unpack_from(">HH23I", data, header)
    require(magic == 0x7009, "ECOFF magic")
    nproc, _, nsym, symtab = fields[5:9]
    nstr, strings, _, _, nfile, files = fields[13:19]
    count = 0
    for i in range(nfile):
        # FDR string and local symbol windows. stEnd indices are file-relative.
        _, source, base, length, first, number = struct.unpack_from(">6I", data, files + 72 * i)
        require(base + length <= nstr and first + number <= nsym, "FDR range")
        names = data[strings + base : strings + base + length]
        pending = {}
        for j in range(number):
            name, value, bits = struct.unpack_from(">3I", data, symtab + 12 * (first + j))
            kind, storage, index = bits >> 26, bits >> 21 & 31, bits & 0xFFFFF
            if storage != 1:  # scText
                continue
            if kind in (6, 14):  # stProc or stStaticProc
                pending[j] = name, value
            elif kind == 8 and index in pending:
                start_name, start = pending.pop(index)
                require(start_name == name and value and not (start | value) & 3, "stEnd")
                count += 1
                unit = names[source : names.index(0, source)].decode()
                symbol = names[name : names.index(0, name)].decode()
                yield start, value, unit, symbol
        require(not pending, "missing stEnd")
    require(count == nproc, "procedure count")


@dataclass(frozen=True)
class Body:
    obj: str
    source: str
    name: str
    pc: int
    code: tuple
    reloc: tuple
    pairs: tuple = ()

    @property
    def size(self):
        return len(self.code) * 4

    def agrees(self, candidate):
        return len(candidate) == len(self.code) and all(
            not ((a ^ b) & ~MASK.get(kind, 0))
            for a, b, kind in zip(self.code, candidate, self.reloc)
        )


def correlate(obj, data, resident, kernel, origin):
    elf = ELFFile(BytesIO(data))
    public = symbols(elf, ".text")
    if not public:
        return "no functions", []
    offsets = {resident[k] - v for k, v in public.items() if k in resident}
    if len(offsets) != 1 or not public.keys() <= resident.keys():
        return "placement", []
    base = offsets.pop()
    code = words(elf.get_section_by_name(".text").data())
    reloc = [0] * len(code)
    records = elf.get_section_by_name(".rel.text")
    pairs = {}
    pending = None
    if records:
        for r in records.iter_relocations():
            offset, kind = r["r_offset"], r["r_info_type"]
            require(not offset % 4 and not reloc[offset // 4] and kind in MASK, obj)
            i = offset // 4
            reloc[i] = kind
            # In these objects, every HI16 has a single following LO16
            # in relocation order. Independent LO16s do not form new pairs.
            if kind == 4:
                require(code[i] >> 26 in (2, 3), "R_MIPS_26")
            elif kind == 5:
                require(pending is None and code[i] >> 26 == 15, "HI16")
                pending = i, r["r_info_sym"]
            elif kind == 6 and pending is not None:
                j, symbol = pending
                require(
                    r["r_info_sym"] == symbol and code[j] >> 16 & 31 == code[i] >> 21 & 31, "LO16"
                )
                pairs[i] = j
                pending = None
    require(pending is None, "unpaired HI16")
    first = (base - origin) // 4
    linked = kernel[first : first + len(code)]
    if base < origin or base % 4 or not Body(obj, "", "", base, code, reloc).agrees(linked):
        return "text", []
    result = []
    for off, size, source, name in procedures(
        data, elf.get_section_by_name(".mdebug")["sh_offset"]
    ):
        require(off + size <= len(code) * 4, "procedure outside object")
        span = slice(off // 4, (off + size) // 4)
        hi_lo = tuple(
            (pairs[i] - span.start, i - span.start)
            for i in range(span.start, span.stop)
            if i in pairs
        )
        require(all(0 <= hi < size // 4 for hi, lo in hi_lo), "split relocation")
        result.append(Body(obj, source, name, base + off, linked[span], tuple(reloc[span]), hi_lo))
    require(set(public.items()) <= {(p.name, p.pc - base) for p in result}, obj)
    return "linked", result


def candidates(body, rom, regions):
    """Seed by a maximal literal run, then compare the complete masked text."""
    start = 0
    runs = []
    for i, kind in enumerate((*body.reloc, -1)):
        if kind:
            runs.append((i - start, start))
            start = i + 1
    length, offset = max(runs)
    require(length > 0, "no literal seed")
    seed = struct.pack(f">{length}I", *body.code[offset : offset + length])
    for region in regions:
        pos = region.start + offset * 4
        while (hit := rom.find(seed, pos, region.end)) >= 0:
            pos = hit + 1
            a = hit - offset * 4
            if a % 4 or a + body.size > region.end:
                continue
            candidate = words(rom[a : a + body.size])
            if body.agrees(candidate):
                yield (region.name, region.vma + a - region.start), candidate


def load(files):
    elf = ELFFile(BytesIO(files.pop(KERNEL)))
    text = elf.get_section_by_name(".kernel.text")
    origin = text["sh_addr"]
    public = symbols(elf, ".kernel.text")
    # The linked segment ends with non-CPU symbols including RSP microcode.
    addr, size = re.search(rb"\.text\s+(\w+)\s+(\w+) seggamecode\.o", files.pop(MAP)).groups()
    require(origin == int(addr, 16), "link map base")
    kernel = words(text.data()[: int(size, 16)])
    bodies = {}
    groups = defaultdict(list)
    for obj, data in sorted(files.items()):
        status, found = correlate(obj, data, public, kernel, origin)
        groups[status].append(obj)
        for body in found:
            require(body.pc not in bodies, body.name)
            bodies[body.pc] = body
    print("resident symbols", len(public), "objects", {k: len(v) for k, v in groups.items()})
    print("procedures", len(bodies))
    data_ranges = []
    for name in (".kernel.data", ".kernel.bss"):
        section = elf.get_section_by_name(name)
        data_ranges.append(range(section["sh_addr"], section["sh_addr"] + section["sh_size"]))
    return bodies, data_ranges


def references(body, code):
    """Resolve direct transfers and signed-low address pairs in the linked image."""
    for i, kind in enumerate(body.reloc):
        if kind == 4:
            yield 0x80000000 | ((code[i] & 0x3FFFFFF) << 2)
    for hi, lo in body.pairs:
        signed = (code[lo] & 0x7FFF) - (code[lo] & 0x8000)
        yield ((code[hi] << 16) + signed) & 0xFFFFFFFF


def compare(bodies, hits, data_ranges):
    """Check referenced procedures first. Use only mutual singletons for data anchors."""
    edges = {}
    by_target = Counter(key for choices in hits.values() for key in choices)
    anchors = defaultdict(set)
    reverse = defaultdict(set)
    for src, choices in hits.items():
        body = bodies[src]
        refs = tuple(references(body, body.code))
        for key, code in choices.items():
            scope, pc = key
            good = bad = 0
            data = set()
            for ref, dest in zip(refs, references(body, code)):
                if src <= ref < src + body.size:
                    bad += dest != pc + ref - src
                elif ref in hits:
                    target = ("global" if dest < BASE else scope, dest)
                    if target in hits[ref]:
                        good += len(hits[ref]) == by_target[target] == 1
                    elif hits[ref] or by_target[target] == 1:
                        bad += 1
                elif scope == "global" and any(ref in r for r in data_ranges):
                    data.add((ref, dest))
            edges[src, key] = good, bad, data
            if not bad and len(choices) == by_target[key] == 1:
                for ref, dest in data:
                    anchors[ref].add((src, dest))
                    reverse[dest].add((src, ref))

    survivors = Counter()
    scores = {}
    for (src, key), (good, bad, data) in edges.items():
        support = 0
        for ref, dest in data:
            peers = {value for owner, value in anchors[ref] if owner != src}
            origins = {value for owner, value in reverse[dest] if owner != src}
            if len(peers) == len(origins) == 1 and dest in peers and ref in origins:
                support += 1
            elif (len(peers) == 1 and dest not in peers) or (
                len(origins) == 1 and ref not in origins
            ):
                bad += 1
        scores[src, key] = good, bad, support
        if not bad:
            survivors[src] += 1
            survivors[key] += 1

    for (src, key), (good, bad, support) in scores.items():
        if bad:
            status = "conflict"
        elif len(hits[src]) == by_target[key] == 1:
            status = "unique"
        elif survivors[src] == survivors[key] == 1 and (good or support):
            status = "graph" if good else "data"
        else:
            status = "ambiguous"
        yield src, key, good, support, bad, status


# Adjacent debug procedures. Only archive addresses are inputs to this check.
RUNS = (
    (0x80088BF8, 5),
    (0x80089EAC, 5),
    (0x8008A2F4, 5),
    (0x8008BE2C, 5),
    (0x8008C0F0, 27),
    (0x8008D96C, 17),
    (0x8008DFB0, 5),
    (0x8008E520, 27),
    (0x8008EAD0, 40),
    (0x800908E8, 12),
    (0x80092200, 13),
    (0x80092BD0, 3),
    (0x80092D70, 3),
)


def ordered(bodies, start, count, rom, regions):
    """Find the complete run once, excluding alignment, and test internal edges."""
    code, reloc, members = [], [], []
    for _ in range(count):
        body = bodies[start + len(code) * 4]
        require(body.obj == bodies[start].obj, "run crosses objects")
        members.append(body)
        code.extend(body.code)
        reloc.extend(body.reloc)
    run = Body(bodies[start].obj, "", "", start, code, reloc)
    hits = list(candidates(run, rom, regions))
    require(len(hits) == 1, f"ordered run {start:08X} has {len(hits)} hits")
    (scope, pc), match = hits[0]
    for body in members:
        off = (body.pc - start) // 4
        actual = references(body, match[off : off + len(body.code)])
        for a, b in zip(references(body, body.code), actual):
            if start <= a < start + run.size:
                require(b == pc + a - start, "internal reference")
    # Two pairs of adjacent stop wrappers should share the same preceding
    # implementation in their own build, even when that body differs.
    if start in (0x80089EAC, 0x8008BE2C):
        for body in members[:2]:
            off = (body.pc - start) // 4
            target = match[off : off + len(body.code)]
            require(
                list(references(body, body.code)) == [start - 272]
                and list(references(body, target)) == [pc - 272],
                "stop callee",
            )
    return scope, pc, run.size


def context(bodies, rom):
    """Relax the copy encoding only for this independent context comparison."""
    targets = {}
    for r in rows("config/context.tsv"):
        pc, size = int(r["start"], 16), int(r["size"])
        code = words(rom[pc - DELTA : pc - DELTA + size])
        choices = [
            body.pc
            for body in bodies.values()
            if body.size == size and all(shape(a) == shape(b) for a, b in zip(body.code, code))
        ]
        require(len(choices) == 1, "context comparison")
        targets[choices[0]] = pc
    calls = defaultdict(Counter)
    for p in bodies.values():
        if p.obj == "MKOS.O":
            for w in p.code:
                dest = 0x80000000 | ((w & 0x3FFFFFF) << 2)
                if w >> 26 == 3 and dest in targets:
                    calls[p.pc][targets[dest]] += 1
    matched = {}
    for r in rows("config/functions.tsv"):
        if r["unit"] == "controller" and r["scope"] == "global":
            a, b = int(r["start"], 16), int(r["end"], 16)
            code = words(rom[a - DELTA : b - DELTA])
            edges = Counter(0x80000000 | ((w & 0x3FFFFFF) << 2) for w in code if w >> 26 == 3)
            for source, pattern in calls.items():
                if all(edges[t] == pattern[t] for t in targets.values()):
                    require(source not in matched, "ambiguous scheduler peer")
                    matched[source] = a
    require(len(matched) == len(set(matched.values())) == 4, "scheduler context calls")
    print("context", " ".join(f"{a:08X}/{b:08X}" for a, b in targets.items()))
    print("scheduler", " ".join(f"{a:08X}/{b:08X}" for a, b in matched.items()))


def report(rom, bodies, data_ranges, details, unmatched, inspect):
    context(bodies, rom)
    regions = [r for r in layout()[0] if r.role == "cpu"]
    for start, count in RUNS:
        scope, pc, size = ordered(bodies, start, count, rom, regions)
        print(f"order {start:08X} {count} {scope} {pc:08X}-{pc + size:08X} {size}")
        if inspect and scope == "global" and pc <= inspect < pc + size:
            require(start + inspect - pc in bodies, "expected a procedure start")
            body = bodies[start + inspect - pc]
            code = words(rom[inspect - DELTA : inspect - DELTA + body.size])
            print("member", body.source, body.name, f"{body.pc:08X}", body.size)
            for a, b in zip(references(body, body.code), references(body, code)):
                print(f"reference {a:08X} {b:08X}")
            return
    require(inspect is None, "expected a global entry within a checked run")
    hits = {
        pc: dict(candidates(body, rom, regions)) for pc, body in bodies.items() if body.size >= 16
    }
    manifest = [
        (r["scope"], int(r["start"], 16), int(r["end"], 16), "manifest")
        for r in rows("config/functions.tsv")
    ]
    for table, status in (("context", "assembly"), ("sdk_external", "sdk")):
        for row in rows(f"config/{table}.tsv"):
            start = int(row["start"], 16)
            manifest.append(("global", start, start + int(row["size"]), status))
    output = []
    totals = Counter()
    lengths = Counter()
    for src, key, good, support, bad, status in compare(bodies, hits, data_ranges):
        scope, pc = key
        body = bodies[src]
        state = "outside"
        for bank, a, b, label in manifest:
            if scope == bank and pc < b and a < pc + body.size:
                state = label if pc == a and pc + body.size == b else "overlap"
                break
        totals[status, state] += 1
        selected = status in ("unique", "graph", "data")
        if selected:
            lengths[state] += body.size
        if details or (unmatched and state == "outside" and selected):
            changed = sum(a != b for a, b in zip(body.code, hits[src][key]))
            output.append(
                (
                    scope,
                    f"{pc:08X}",
                    body.size,
                    state,
                    status,
                    f"{src:08X}",
                    body.obj,
                    body.source,
                    body.name,
                    len(hits[src]),
                    sum(map(bool, body.reloc)),
                    changed,
                    good,
                    support,
                    bad,
                    NOTES.get((scope, f"{pc:08X}"), "-"),
                )
            )
    print("searched", len(hits), "with hits", sum(bool(h) for h in hits.values()))
    print("pairs", dict(sorted(totals.items())))
    print("candidate bytes (no credit)", dict(sorted(lengths.items())))
    if output:
        print(
            "scope entry bytes ownership status archive object module procedure hits reloc changed refs shared_data conflicts note"
        )
        for row in sorted(output):
            print(*row)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    parser.add_argument("trilogy")
    listing = parser.add_mutually_exclusive_group()
    listing.add_argument("--details", action="store_true", help="print private pair table")
    listing.add_argument(
        "--unmatched", action="store_true", help="list outside leads, including holds"
    )
    listing.add_argument(
        "--inspect",
        type=lambda value: int(value, 16),
        help="compare references for one MKMSZ global entry in a checked run",
    )
    args = parser.parse_args()
    rom = read_rom(args.rom)
    bodies, data_ranges = load(inputs(args.trilogy))
    report(rom, bodies, data_ranges, args.details, args.unmatched, args.inspect)
