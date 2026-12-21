"""Prism I: compare N64 and PS1 presentation and gameplay data families.

Private inputs, read only. Nothing decoded is written. Reports counts and
equality classes only, never media bytes. Formats follow the canonical Wiki
(fighter script grammar, native image type 5, stage scene and geometry
files); the PS1 readings were checked here, not assumed.
"""

import argparse
from collections import Counter
import difflib
import hashlib
import struct
import zipfile

from layout import read_rom, require, rows
from packages import decode as lzw

# PS1 bank -> N64 global file ID. Pairing evidence is printed for every row.
CHARACTERS = {
    "CHARS/ASASSIN2": "1C", "CHARS/ASASSIN3": "1D", "CHARS/ASS2": "1E", "CHARS/ASSASSIN": "1F",
    "CHARS/FAST": "20", "CHARS/FIREGOD": "21", "CHARS/GRUNT": "22", "CHARS/GRUNT2": "23",
    "CHARS/HOVMONK": "24", "CHARS/HULK": "25", "CHARS2/MKSZ": "87", "CHARS2/MONK": "88",
    "CHARS2/MONK2": "89", "CHARS2/MONK3": "8A", "CHARS2/MONK4": "8B", "CHARS2/MONK5": "8C",
    "CHARS2/MONK6": "8D", "CHARS2/PGRUNT1": "8E", "CHARS2/PGRUNT2": "8F", "CHARS2/PGRUNT3": "90",
    "CHARS2/PGRUNT4": "91", "CHARS2/QUANCHI": "93", "CHARS2/QUANCHI2": "94",
    "CHARS2/SCORPION": "95", "CHARS2/SHINNOK": "96", "CHARS2/WATERFX": "97",
    "CHARS2/WATERGOD": "98", "CHARS2/WINDGOD": "99",
}
PS1_ONLY = ("CHARS/HANGLID", "CHARS/HEADLESS", "CHARS/HOUND", "CHARS2/PGRUNT5")
SCENES = {"TEMPLE": "61", "EARTH": "31", "WATER": "70", "WIND": "7B", "PRISON": "4A",
          "FIRE": "36", "FORTRESS": "44", "BRIDGE": "28"}
GEOMETRY = {"BRIDGE/BRIDGE": "2C", "EARTH/EARTH": "35", "FIRE/FIRE": "3A", "FIRE2/FIRE2": "41",
            "FORTRESS/FORTRESS": "48", "PRISON/PRISON": "4E", "TEMPLE/TEMPLE": "65",
            "THRONERM/THRONERM": "6F", "WATER/WATER": "74", "WATER/WTRGOD": "7A",
            "WIND/WIND": "7F", "WIND/WINDGD": "86"}
SSEQ = (0x976D40, 0x9B0650)  # N64 sseq_header through event_tracks in config/layout.tsv

# Script control tokens and operand words (Wiki fighter script grammar).
OPERANDS = {1: 1, 2: 0, 3: 1, 4: 1, 5: 1, 6: 1, 7: 1, 8: 2, 9: 0, 10: 1, 11: 1, 12: 0, 13: 0,
            14: 0, 15: 1, 16: 2}


def word(data, offset, fmt):
    return struct.unpack_from(fmt + "I", data, offset)[0]


def groups(n64, ps1):
    """Classify aligned four-byte groups: swapped word, swapped halfwords, same bytes, other."""
    c = Counter()
    for i in range(0, min(len(n64), len(ps1)) - 3, 4):
        a, b = n64[i:i + 4], ps1[i:i + 4]
        if a == b[::-1]:
            c["word"] += 1
        elif a[:2] == b[1::-1] and a[2:] == b[:1:-1]:
            c["half"] += 1
        elif a == b:
            c["bytes"] += 1
        else:
            c["other"] += 1
    return c


def type5_images(data, fmt):
    """Wrapper headers 05000000 with plausible dimensions and a backward table pointer."""
    found = []
    for o in range(0, len(data) - 12, 4):
        if word(data, o, fmt) != 0x05000000:
            continue
        rel = struct.unpack_from(fmt + "i", data, o + 4)[0]
        dims = word(data, o + 8, fmt)
        if 0 < dims >> 16 < 1024 and 0 < dims & 0xFFFF < 1024 and -o <= rel < 0:
            found.append((o, dims >> 16, dims & 0xFFFF, o + rel))
    return found


class Bits:
    """MSB-first reader over bytes, or over 32-bit little-endian words."""

    def __init__(self, data, words=False):
        self.data, self.words, self.pos = data, words, 0

    def read(self, count):
        value = 0
        for _ in range(count):
            p = self.pos
            if self.words:
                w = int.from_bytes(self.data[4 * (p >> 5):4 * (p >> 5) + 4], "little")
                bit = w >> (31 - (p & 31)) & 1
            else:
                bit = self.data[p >> 3] >> (7 - (p & 7)) & 1
            value = value << 1 | bit
            self.pos += 1
        return value


def decode_type5(data, image, fmt):
    """Indexed pixels of one type-5 image. PS1 streams are read through LE words."""
    def u(o, f):
        return struct.unpack_from(fmt + f, data, o)[0]

    table = image + u(image + 4, "i")
    dims = u(image + 8, "I")
    height, width = dims >> 16, dims & 0xFFFF
    rows_per_block, count = u(table, "H"), u(table + 2, "H")
    patterns = table + 4 + 104 * count
    reader = Bits(memoryview(data)[image + 12:], fmt == "<")
    model = reader.read(6)
    require(model < count, "type-5 model")
    m = table + 4 + 104 * model
    offset, bpp = u(m, "I"), u(m + 4, "H")
    normal_bits = [u(m + 6 + 2 * i, "H") for i in range(13)]
    zero_bits = [u(m + 32 + 2 * i, "H") for i in range(3)]
    normal_base = [u(m + 40 + 4 * i, "I") for i in range(13)]
    zero_base = [u(m + 92 + 4 * i, "I") for i in range(3)]
    wide = width // 4
    total = wide * (height // rows_per_block)
    size = rows_per_block * 4 * bpp // 8
    out = bytearray(width * height)
    block = 0
    while block < total:
        code = reader.read(4)
        if code < 13:
            index = normal_base[code] + reader.read(normal_bits[code])
            start = patterns + offset + index * size
            require(start + size <= len(data), "type-5 pattern range")
            pattern = Bits(data[start:start + size])
            pixels = [pattern.read(bpp) for _ in range(rows_per_block * 4)]
            y, x = divmod(block, wide)
            for r in range(rows_per_block):
                t = (y * rows_per_block + r) * width + x * 4
                out[t:t + 4] = bytes(pixels[r * 4:r * 4 + 4])
            block += 1
        else:
            block += zero_base[code - 13] + reader.read(zero_bits[code - 13]) + 1
            require(block <= total, "type-5 run")
    return width, height, bytes(out), reader.pos


def decode_script(data, fmt, lo, hi):
    """Linear decode of a script region: (offset, kind, operands)."""
    out, o = [], lo
    while o < hi:
        v = word(data, o, fmt)
        if v == 0 or v > 16:
            out.append((o, "end" if v == 0 else "frame", (v,) if v else ()))
            o += 4
            continue
        n = OPERANDS[v]
        args = [word(data, o + 4 + 4 * i, fmt) for i in range(n)]
        if v == 6 and args[0] in (1, 2):  # callbacks 1 and 2 consume one more word
            args.append(word(data, o + 8, fmt))
            n += 1
        out.append((o, v, tuple(args)))
        o += 4 + 4 * n
    return out


def frame_geometry(data, fmt, shape):
    """(width, height, anchor x, anchor y) halfwords of each descriptor in a shape."""
    h = fmt + "h"
    result, o = [], shape
    while o + 4 <= len(data) and len(result) < 8:
        d = word(data, o, fmt)
        if d == 0:
            break
        if not 4 <= d <= len(data) - 12:
            return None
        result.append(tuple(struct.unpack_from(h, data, d + k)[0] for k in (4, 6, 8, 10)))
        o += 4
    return tuple(result)


def halves(value, fmt):
    """Signed halfword pair of a word operand, in memory order."""
    raw = struct.pack(fmt + "I", value)
    return struct.unpack(fmt + "2h", raw)


class Inputs:
    def __init__(self, rom, archive):
        self.rom = read_rom(rom)
        self.files = {r["id"]: r for r in rows("config/files.tsv")}
        self.zip = zipfile.ZipFile(archive)

    def n64(self, ident):
        r = self.files[ident]
        blob = self.rom[int(r["start"], 16):int(r["end"], 16)]
        return bytes(lzw(blob)[0]) if r["flag"] == "1" else blob

    def ps1(self, name):
        return self.zip.read(name)


def characters(inp):
    print("character banks (PS1 file / N64 file):")
    summary = Counter()
    for name, ident in CHARACTERS.items():
        p, n = inp.ps1(name + ".BIN"), inp.n64(ident)
        g = groups(n, p)
        a, b = type5_images(n, ">"), type5_images(p, "<")
        dims = sum((Counter(x[1:3] for x in a) & Counter(x[1:3] for x in b)).values())
        total = sum(g.values())
        same = g["word"] + g["half"] + g["bytes"]
        kind = "endian-equivalent" if same >= 0.99 * total and len(n) - len(p) in range(0, 16) \
            else "re-encoded"
        summary[kind] += 1
        print(f"  {name:16s} {ident} sizes {len(n)}/{len(p)} groups equal {same}/{total} "
              f"images {len(a)}/{len(b)} same dims {dims} -> {kind}")
    print("  summary:", dict(summary))
    for name in PS1_ONLY:
        p = inp.ps1(name + ".BIN")
        print(f"  {name}: {len(p)} bytes, {len(type5_images(p, '<'))} type-5 images, no N64 pair")
    return summary


def subzero(inp):
    n, p = inp.n64("87"), inp.ps1("CHARS2/MKSZ.BIN")
    table_n = [word(n, 4 * i, ">") for i in range(80)]
    table_p = [word(p, 4 * i, "<") for i in range(80)]
    require(table_p[7] == table_p[8] == table_n[7] and table_n[8] == table_n[7] + 0x14, "phase 7")
    shifted = [i for i, (x, y) in enumerate(zip(table_n, table_p)) if x != y]
    require(all(table_n[i] - table_p[i] == 0x14 and table_n[i] > 0x468 for i in shifted),
            "table offsets")
    print(f"Sub-Zero bank: first 80 table words equal except {len(shifted)} entries shifted by 0x14 "
          "after an N64-only phase; PS1 entries 7 and 8 share one phase")
    # Script words end at +F88 in both banks (pointer words follow).
    sn = decode_script(n, ">", 0x1B0, 0xF88)
    sp = decode_script(p, "<", 0x1B0, 0xF88 - 0x14)
    extra = [t for t in sn if 0x468 <= t[0] < 0x47C]
    require([t[1] for t in extra] == ["frame"] * 4 + ["end"], "N64-only phase")
    sn = [t for t in sn if not 0x468 <= t[0] < 0x47C]
    require(len(sn) == len(sp) and all(a[1] == b[1] for a, b in zip(sn, sp)), "token order")
    tokens = Counter(a[1] for a in sn)
    same_frames = diff_frames = 0
    periods = placement = 0
    for a, b in zip(sn, sp):
        if a[1] == "frame":
            if frame_geometry(n, ">", a[2][0]) == frame_geometry(p, "<", b[2][0]):
                same_frames += 1
            else:
                diff_frames += 1
        elif a[1] == 6:
            require(a[2] == b[2], "callback operands")
            periods += a[2][0] == 1
        elif a[1] == 10:
            require(halves(a[2][0], ">") == halves(b[2][0], "<"), "placement operand")
            placement += 1
        elif a[1] in (2, 3, 9, 13, 14, "end"):
            require(a[2] == b[2], "operands")
    print(f"  script tokens {len(sn)} aligned in order after removing one N64-only 4-frame "
          f"phase at +468 (PS1 table entries 7 and 8 share one phase)")
    print(f"  tokens {dict(sorted((str(k), v) for k, v in tokens.items()))}")
    print(f"  frame references with equal geometry {same_frames}, different {diff_frames}; "
          f"token-6 operands {tokens[6]} equal; placement pairs {placement} equal as halfwords")
    a, b = type5_images(n, ">"), type5_images(p, "<")
    require(len(a) == len(b), "image count")
    c = Counter()
    for (oa, *_), (ob, *_) in zip(a, b):
        wa, ha, pa, _ = decode_type5(n, oa, ">")
        wb, hb, pb, _ = decode_type5(p, ob, "<")
        if (wa, ha) != (wb, hb):
            c["dims"] += 1
            continue
        c["pixels"] += len(pa)
        c["masks equal"] += all((x == 0) == (y == 0) for x, y in zip(pa, pb))
        c["identical"] += pa == pb
        diff = [abs(x - y) for x, y in zip(pa, pb) if x != y]
        c["different pixels"] += len(diff)
        c["off by one"] += diff.count(1)
    print(f"  type-5 images {len(a)}: {c['dims']} different sizes; of the rest "
          f"{c['identical']} identical, {c['masks equal']} equal transparency masks, "
          f"{c['different pixels']}/{c['pixels']} indices differ ({c['off by one']} by one)")
    return c


def firegod(inp):
    """The other re-encoded bank: same scripts, redrawn frames."""
    n, p = inp.n64("21"), inp.ps1("CHARS/FIREGOD.BIN")
    table = [word(n, 4 * i, ">") for i in range(113)]
    require(table == [word(p, 4 * i, "<") for i in range(113)], "FIREGOD table")
    lo, last = min(x for x in table if x), max(table)
    require(lo == 4 * len(table), "script start")

    def phases(data, fmt):
        out = decode_script(data, fmt, lo, last + 0x80)
        return next(out[:i + 1] for i, t in enumerate(out) if t[0] >= last and t[1] == "end")

    sn, sp = phases(n, ">"), phases(p, "<")
    require(len(sn) == len(sp) and all(a[:2] == b[:2] for a, b in zip(sn, sp)), "token order")
    frames = control = 0
    same = Counter()
    for a, b in zip(sn, sp):
        if a[1] == "frame":
            ga, gb = frame_geometry(n, ">", a[2][0]), frame_geometry(p, "<", b[2][0])
            require(ga is not None and gb is not None and len(ga) == len(gb), "descriptor count")
            frames += 1
            same[ga == gb] += 1
        elif a[1] == 10:
            require(halves(a[2][0], ">") == halves(b[2][0], "<"), "placement operand")
            control += 1
        else:
            require(a[2] == b[2], "operands")
            control += 1
    print(f"FIREGOD bank: 113 table words equal; {len(sn)} script tokens at the same offsets "
          f"through +{sn[-1][0]:X}; {control} control and end tokens with equal operands; "
          f"{frames} frame references with equal descriptor counts, "
          f"{same[True]} with equal geometry")


def stages(inp):
    print("stage scene files (PS1 .LVL / N64):")
    for stage, ident in SCENES.items():
        n, p = inp.n64(ident), inp.ps1(f"LEVELS/{stage}/{stage}.LVL")
        hn, hp = struct.unpack_from(">4I", n), struct.unpack_from("<4I", p)
        require(hn[0] == hp[0] == 0xAABBCCDD, "scene magic")
        objects = min(hn[1], hp[1])
        same = Counter()
        for k in range(objects):
            o = 0x18 + 0x48 * k
            pose_n = struct.unpack_from(">9h", n, o + 0x18) + struct.unpack_from(">3i", n, o + 0x2C)
            pose_p = struct.unpack_from("<9h", p, o + 0x18) + struct.unpack_from("<3i", p, o + 0x2C)
            same["placement"] += pose_n == pose_p
            same["flags"] += struct.unpack_from(">Hh", n, o + 0x38) == struct.unpack_from("<Hh", p, o + 0x38)
            same["faces"] += word(n, o, ">") == word(p, o, "<")
        print(f"  {stage:8s} {ident} objects {hn[1]}/{hp[1]} faces {hn[2]}/{hp[2]}; of {objects} "
              f"objects placement {same['placement']}, flags {same['flags']}, face counts {same['faces']}")
    print("stage geometry files (PS1 .WAL / N64):")
    for name, ident in GEOMETRY.items():
        n, p = inp.n64(ident), inp.ps1(f"LEVELS/{name}.WAL")
        require(word(n, 0, ">") == word(p, 0, "<") == 0x00112233, "geometry magic")
        g = groups(n, p)
        print(f"  {name:18s} {ident} sizes {len(n)}/{len(p)} equal groups "
              f"{g['word'] + g['half'] + g['bytes']}/{sum(g.values())}")
    n, p = inp.n64("2C"), inp.ps1("LEVELS/BRIDGE/BRIDGE.WAL")
    a = [n[i:i + 4] for i in range(0, len(n), 4)]
    seen = set(a)
    b = []
    for i in range(0, len(p), 4):
        x = p[i:i + 4]
        b.append(x[::-1] if x[::-1] in seen else x[1::-1] + x[:1:-1])
    sm = difflib.SequenceMatcher(None, a, b, autojunk=False)
    ops = Counter(o[0] for o in sm.get_opcodes() if o[0] != "equal")
    print(f"  Bridge alignment: {sum(m.size for m in sm.get_matching_blocks())} equal groups, "
          f"edits {dict(ops)}")


def audio(inp):
    n = inp.rom[SSEQ[0]:SSEQ[1]]
    p = inp.ps1("LSDS/SUBZERO.WSD")
    require(n[:4] == p[:4] == b"SSEQ", "sequence magic")

    def parse(d, fmt):
        count = struct.unpack_from(fmt + "H", d, 14)[0]
        entries = [struct.unpack_from(fmt + "HHIII", d, 32 + 16 * i) for i in range(count)]
        base = 32 + 16 * count
        offsets = sorted({e[3] for e in entries} | {len(d) - base})
        bodies = []
        for e in entries:
            end = offsets[offsets.index(e[3]) + 1]
            bodies.append(d[base + e[3]:base + end])
        return bodies

    bn, bp = parse(n, ">"), parse(p, "<")
    aligned = sum(x[32:] == y[32:] for x, y in zip(bn, bp))
    hn = Counter(hashlib.sha256(x[32:]).digest() for x in bn)
    hp = Counter(hashlib.sha256(x[32:]).digest() for x in bp)
    print(f"sequences N64 {len(bn)}, PS1 {len(bp)}; event bodies equal after the 32-byte track "
          f"header: {aligned} at the same index, {sum((hn & hp).values())} as a multiset")


def pickups(inp):
    """Ordinary 0x30-byte records: N64 stage rows from config/pickups.tsv, PS1 stage overlays."""
    overlays = {n: inp.zip.read(n) for n in inp.zip.namelist() if n.endswith(".OVR")}
    callbacks, equal, total = {}, 0, 0
    for r in rows("config/pickups.tsv"):
        first, count = int(r["first"], 16), int(r["count"])
        starts = set()
        for i in range(count):
            rec = inp.rom[first + 0x30 * i:first + 0x30 * (i + 1)]
            key = struct.pack("<3i", *struct.unpack(">3i", rec[:12]))
            hits = [(n, d.find(key)) for n, d in overlays.items() if d.find(key) >= 0]
            require(len(hits) == 1, f"{r['scope']} record {i}")
            name, at = hits[0]
            starts.add((name, at - 0x30 * i))
            other = overlays[name][at:at + 0x30]
            total += 1
            # +18 callback and +28 presentation pointer are addresses in each image.
            equal += all(rec[o:o + 4] == other[o:o + 4][::-1] for o in range(0, 0x30, 4)
                         if o not in (0x18, 0x28))
            # Overlay VAs overlap across stages, so overlay callbacks keep their scope.
            cn, cp = word(rec, 0x18, ">"), word(other, 0x18, "<")
            key = (r["scope"] if cn >= 0x802ECE30 else "resident", cn)
            callbacks.setdefault(key, set()).add((name if cp >= 0x80130FF8 else "resident", cp))
        require(len(starts) == 1, "records are contiguous in one overlay")
        print(f"  {r['scope']:17s} {count:2d} records at {starts.pop()[0]} +{at - 0x30 * i:X}")
    one_to_one = all(len(v) == 1 for v in callbacks.values()) and \
        len({next(iter(v)) for v in callbacks.values()}) == len(callbacks)
    print(f"pickups: {equal}/{total} records equal in every non-pointer word; "
          f"{len(callbacks)} distinct callbacks map one-to-one: {one_to_one}")
    for (scope, n64), ps1 in sorted(callbacks.items(), key=lambda kv: kv[0][1]):
        print(f"  callback {scope}:{n64:08X} -> "
              f"{' '.join(f'{where}:{va:08X}' for where, va in sorted(ps1))}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rom", required=True)
    parser.add_argument("--ps1", required=True)
    parts = (("characters", characters), ("subzero", subzero), ("firegod", firegod),
             ("stages", stages), ("audio", audio), ("pickups", pickups))
    parser.add_argument("--part", choices=("all",) + tuple(name for name, _ in parts),
                        default="all")
    args = parser.parse_args()
    inp = Inputs(args.rom, args.ps1)
    for name, fn in parts:
        if args.part in ("all", name):
            fn(inp)


if __name__ == "__main__":
    main()
