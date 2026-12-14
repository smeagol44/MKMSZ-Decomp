"""All ROM intervals are half-open. Address identity includes the scope."""
import csv
import hashlib
import struct
from dataclasses import dataclass
from pathlib import Path

SHA = "9c18254abf6722b95aa782fcd310bd95f6bcf147da66beb77ce32ca90673ffc6"
SIZE = 0x1000000
DELTA = 0x7FFFF400
BASE = 0x802ECE30
OUT = Path("build")


def require(condition, message):
    if not condition:
        raise ValueError(message)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def read_rom(path):
    data = Path(path).read_bytes()
    require(len(data) == SIZE and digest(data) == SHA, "expected clean NMYE Rev 0 z64")
    return data


def rows(path):
    with open(path, encoding="utf-8") as f:
        return list(csv.DictReader(f, delimiter="\t", quoting=csv.QUOTE_NONE))


@dataclass(frozen=True)
class Region:
    start: int
    end: int
    role: str
    name: str

    @property
    def vma(self):
        return BASE if self.name.startswith("overlay_") else self.start + DELTA


def partition(regions, start, end):
    for r in regions:
        require(r.start == start and r.end > start, f"gap/overlap at {start:X}: {r}")
        start = r.end
    require(start == end, f"wrong end: {start:X} vs {end:X}")


def layout():
    regions, packages = [], []
    table = bytearray(172 * 12)
    overlays = {int(r["id"], 16): r for r in rows("config/overlays.tsv")}
    seen = set()
    for row in rows("config/files.tsv"):
        i, a, e, f = (int(row[k], 16) for k in ("id", "start", "end", "flag"))
        require(i not in seen and 0x1C <= i < 172 and a % 16 == e % 16 == 0
                and f in (0, 1), f"bad package {row}")
        seen.add(i)
        struct.pack_into(">III", table, 12 * i, a, e, f)
        if i in overlays:
            ov = overlays[i]
            cut = int(ov["text_end"], 16)
            require(f == 0 and a < cut < e, ov)
            packages.append(Region(a, cut, "cpu", ov["scope"]))
            packages.append(Region(cut, e, "binary", f"file_{i:02x}_data"))
        else:
            packages.append(Region(a, e, "binary", f"file_{i:02x}"))
    require(seen == set(range(28, 172)) - {0x92} and set(overlays) == set(range(155, 163)),
            "unexpected file IDs")
    for row in rows("config/layout.tsv"):
        a, e = (int(row[k], 16) for k in ("start", "end"))
        if row["role"] == "files":
            regions.extend(sorted((p for p in packages if a <= p.start < e), key=lambda p: p.start))
        else:
            regions.append(Region(a, e, row["role"], row["name"]))
    partition(regions, 0, SIZE)
    require(len(regions) == len(set(r.name for r in regions)), "duplicate region")
    return regions, bytes(table)


def audit_audio(rom):
    require(struct.unpack_from(">HH", rom, 0x94F94C) == (60, 598), "loop/book counts")
    for addr, magic in [(0x947C80, b"SN64"), (0x976D40, b"SSEQ")]:
        require(rom[addr:addr + 4] == magic, hex(addr))
    for table, count, stride, base, end, reverse in [
            (0x94C138, 598, 24, 0x9B0650, 0xD2DA50, False),
            (0x976D60, 590, 16, 0x979240, 0x9B0650, True)]:
        limits = []
        for i in range(count):
            x, y = struct.unpack_from(">II", rom, table + stride * i + (4 if reverse else 0))
            limits.append(base + x + y)
        require(max(limits) == end, f"bad audio extent: {table:X}")


def audit_code(rom, regions):
    """Check independent references to candidate extents and loader destinations."""
    gfx = struct.unpack_from(">10I", rom, 0x9B148)
    require(gfx[:8] == (1, 0, 0x80098270, 0, 0x80099160, 4096, 0x800A9790, 2048), gfx)
    require(rom.startswith(b"RSP Gfx ucode F3DLX.Rej     1.21", 0xAA640), "RSP data")
    by_name = {r.name: r for r in regions}
    for n, name in enumerate(["initial", "0", "1", "2", "3"]):
        offset, last, dest = struct.unpack_from(">IHH", rom, 0xAA390+8*n)
        r = by_name["rsp_gfx_"+name]
        require((offset, last+1, dest) == (r.start-0x99D60, r.end-r.start,
                (0x1080, 0x1000, 0x18C0, 0x18C0, 0x18C0)[n]), name)
    sites = {}
    for pc in range(0x1050, 0x98E70, 4):
        # jal raw_file_load / addu a1,s1,zero
        if struct.unpack_from(">II", rom, pc) != (0x0C019759, 0x02202821):
            continue
        for dist in (12, 20):
            arg, hi, lo = struct.unpack_from(">III", rom, pc-dist)
            if (hi, lo) == (0x3C11802F, 0x2631CE30) and 0x2404009B <= arg <= 0x240400A2:
                sites[arg & 255] = pc
    require(set(sites) == set(range(0x9B, 0xA3)), "missing stage load")
    report = ["scope\trom_start\trom_end\tvma\twords\tdistinct_internal_jals\tjr_ra\tsp_decrements"]
    for r in regions:
        if r.role != "cpu":
            continue
        code = [x for x, in struct.iter_unpack(">I", rom[r.start:r.end])]
        require(code[-2] == 0x03E00008, f"{r.name}: check text end")
        calls = {0x80000000 | ((w & 0x3FFFFFF) << 2) for w in code if w >> 26 == 3}
        local = {x for x in calls if r.vma <= x < r.vma + r.end - r.start}
        frames = sum(w >> 16 == 0x27BD and bool(w & 0x8000) for w in code)
        report.append(f"{r.name}\t{r.start:08X}\t{r.end:08X}\t{r.vma:08X}\t{len(code)}"
                      f"\t{len(local)}\t{code.count(0x03E00008)}\t{frames}")
    (OUT/"code.tsv").write_text("\n".join(report)+"\n")
    return sites
