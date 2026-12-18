"""Select a stratified panel before running independent synthetic probes."""

import argparse
import csv
import hashlib
import struct
import sys
from pathlib import Path

from rapidfuzz.distance import Levenshtein
from unicorn import (
    Uc,
    UcError,
    UC_ARCH_MIPS,
    UC_MODE_BIG_ENDIAN,
    UC_MODE_LITTLE_ENDIAN,
    UC_MODE_MIPS32,
    UC_HOOK_CODE,
    UC_HOOK_MEM_WRITE,
)
from unicorn.mips_const import (
    UC_MIPS_REG_RA,
    UC_MIPS_REG_SP,
    UC_MIPS_REG_GP,
    UC_MIPS_REG_PC,
    UC_MIPS_REG_A0,
    UC_MIPS_REG_V0,
)

sys.path.insert(0, str(Path("tools").resolve()))
import layout as n64_layout
import ports
from layout import rows, read_rom, layout, require
from ports import load_ps, words, JR, PS, OVR, jal_targets, analyze
from port_checks import EDGES

ORACLE = dict(
    EDGES
    + (
        (0x800741B4, 0x8004B004),
        (0x80075320, 0x8004BF6C),
        (0x80075448, 0x8004C0B0),
        (0x8007AD00, 0x80051DC8),
        (0x8007AD4C, 0x80051E18),
        (0x80031724, 0x80043958),
        (0x80074084, 0x8004AEEC),
    )
)
RETURN = 0x803F0000


def probe(seq, pc, ps, seed):
    """Trace a bounded path with opaque callees. Reject escapes, faults and timeouts."""
    cpu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | (UC_MODE_LITTLE_ENDIAN if ps else UC_MODE_BIG_ENDIAN))
    cpu.mem_map(0, 0x400000)
    cpu.mem_write(pc & 0xFFFFFF, struct.pack(("<" if ps else ">") + f"{len(seq)}I", *seq))
    endian = "<" if ps else ">"
    cpu.mem_write(0xD8118 if ps else 0x2ECE20, struct.pack(endian + "I", 0x80380000))
    cpu.reg_write(UC_MIPS_REG_SP, 0x803D0000)
    cpu.reg_write(UC_MIPS_REG_RA, RETURN)
    if ps:
        cpu.reg_write(UC_MIPS_REG_GP, 0x800D75AC)
    for i in range(4):
        ptr = 0x80310000 + i * 0x10000
        cpu.mem_write(ptr & 0xFFFFFF, bytes([seed]) * 4096)
        cpu.mem_write((ptr & 0xFFFFFF) + 0x7C, struct.pack(endian + "I", 0x80370000))
        cpu.reg_write(UC_MIPS_REG_A0 + i, ptr if seed != 2 else i + 1)
    events = []
    resume = None

    def step(uc, addr, size, _):
        nonlocal resume
        if resume is not None and addr != resume - 4:
            events.append(("call",))
            uc.reg_write(UC_MIPS_REG_V0, 0x80360000 if seed == 1 else 0)
            uc.reg_write(UC_MIPS_REG_PC, resume)
            resume = None
            return
        if not pc <= addr < pc + 4 * len(seq):
            uc.emu_stop()
            return
        w = seq[(addr - pc) // 4]
        if w >> 26 == 3 or w & 0xFC00003F == 9:
            resume = addr + 8

    def store(uc, access, addr, size, value, _):
        if not 0x3C0000 <= (addr & 0xFFFFFF) < 0x3E0000:
            events.append(("store", size, value if -256 <= value <= 255 else "other"))

    cpu.hook_add(UC_HOOK_CODE, step)
    cpu.hook_add(UC_HOOK_MEM_WRITE, store)
    try:
        cpu.emu_start(pc, RETURN, count=1500)
    except UcError:
        return None
    if cpu.reg_read(UC_MIPS_REG_PC) != RETURN or resume is not None:
        return None
    return events, cpu.reg_read(UC_MIPS_REG_V0)


def window(seq, base, pc):
    start = (pc - base) // 4
    return seq[start : seq.index(JR, start, start + 512) + 2]


def shape(seq):
    return [(w & 63) + 64 if w >> 26 == 0 else w >> 26 for w in seq if w]


def effects(seq):
    # Ordered static proxy. Exclude stack saves, retain store widths and calls.
    return [
        w >> 26
        for w in seq
        if w >> 26 == 3 or ((w >> 26) in (40, 41, 42, 43, 46) and (w >> 21 & 31) != 29)
    ]


TASK1_SHA256 = "eb46b7aa8884254994fa51842ac5cbb0fa28a1461f39e04f68db5078ab5cef4f"


def known_entries(historical=None):
    """Entry membership affects eligibility and the 0.06 ranking bonus."""
    if historical is not None:
        require(hashlib.sha256(historical.read_bytes()).hexdigest() == TASK1_SHA256,
                "wrong Task 1 ranking manifest")
    return {(r["scope"], int(r["start"], 16))
            for r in rows(historical or "config/functions.tsv")}


def panel(rom, archive, known=None):
    exe, overlays = load_ps(archive)
    pool = rows("build/ps1/candidates.tsv")
    if known is None:
        known = known_entries()
    frontier = {(r["scope"], int(r["entry"], 16)) for r in rows("config/frontier_task5.tsv")}
    resident_map = {
        int(row["n64"], 16): int(row["ps1"], 16) for row in pool if row["scope"] == "global"
    }
    resident_map.update(ORACLE)
    for r in layout()[0]:
        if r.role != "cpu":
            continue
        resident = r.name == "global"
        left = words(rom[r.start : r.end], ">")
        right = words(exe if resident else overlays["OVERLAYS/" + r.name[8:].upper() + ".OVR"], "<")
        base = PS if resident else OVR
        ln, rp = jal_targets(left), jal_targets(right)
        mapping = resident_map | {
            int(row["n64"], 16): int(row["ps1"], 16)
            for row in pool
            if row["scope"] == r.name and not resident
        }
        candidates = []
        if resident:
            candidates.extend((-2, a, b, "oracle", "") for a, b in ORACLE.items())
        for row in pool:
            if row["scope"] != r.name:
                continue
            a, b = (int(row[k], 16) for k in ("n64", "ps1"))
            x, y = window(left, r.vma, a), window(right, base, b)
            if min(len(x), len(y)) < 16:
                continue
            if (r.name, a) not in known | frontier and a not in ln:
                continue
            idx = (b - base) // 4
            if b not in rp and not (idx >= 2 and right[idx - 2] == JR) and b not in right:
                continue

            def frame(seq):
                return seq[0] >> 16 == 0x27BD and seq[0] & 0x8000

            if not ((a in ln or (r.name, a) in known or frame(x)) and (b in rp or frame(y))):
                continue
            score = float(row["similarity"])
            if score < 0.85:
                continue
            # Prefer longer discriminative shapes and unintegrated N64 sites.
            weight = score + min(len(x), 100) / 500 + 0.06 * ((r.name, a) not in known)
            candidates.append((-weight, a, b, row["similarity"], row["margin"]))
        used_n, used_p = set(), set()
        limit = 68 if resident else 4
        chosen = []
        for _, a, b, score, margin in sorted(candidates):
            x, y = window(left, r.vma, a), window(right, base, b)
            nx, py = set(range(a, a + 4 * len(x), 4)), set(range(b, b + 4 * len(y), 4))
            if nx & used_n or py & used_p:
                continue
            used_n.update(nx)
            used_p.update(py)
            chosen.append((a, b, x, y, score, margin))
            if len(chosen) == limit:
                break
        require(len(chosen) == limit, (r.name, len(chosen), len(candidates)))
        for a, b, x, y, score, margin in chosen:
            paired = same = v0 = active = 0
            for seed in range(3):
                u, v = probe(x, a, False, seed), probe(y, b, True, seed)
                if u is not None and v is not None:
                    paired += 1
                    same += u[0] == v[0]
                    active += bool(u[0]) and u[0] == v[0]
                    v0 += u[1] == v[1]

            # Require identical call counts for positional comparison.
            def calls(seq):
                return [0x80000000 | ((w & 0x3FFFFFF) << 2) for w in seq if w >> 26 == 3]

            cx, cy = calls(x), calls(y)
            comparable = [
                (mapping[u], v)
                for u, v in zip(cx, cy)
                if u in mapping and u != a and len(cx) == len(cy)
            ]
            agree = sum(u == v for u, v in comparable)
            ex, ey = effects(x), effects(y)
            effect = f"{Levenshtein.normalized_similarity(ex, ey):.4f}" if ex or ey else "-"
            yield [
                r.name,
                f"{a:08X}",
                f"{b:08X}",
                len(x),
                len(y),
                f"{Levenshtein.normalized_similarity(shape(x),shape(y)):.4f}",
                score,
                margin,
                effect,
                len(cx),
                len(cy),
                len(comparable),
                agree,
                paired,
                same,
                active,
                v0,
            ]


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    parser.add_argument("archive")
    parser.add_argument("myth", type=Path)
    parser.add_argument("--task1-manifest", type=Path,
                        help="replay the pinned 69bf2a5 ranking instead of live selection")
    args = parser.parse_args()
    known = known_entries(args.task1_manifest)
    rom = read_rom(args.rom)
    ports.OUT = n64_layout.OUT = Path("build/ps1")
    ports.OUT.mkdir(parents=True, exist_ok=True)
    analyze(rom, args.archive, args.myth)
    result = list(panel(rom, args.archive, known))
    require(len(result) == 100 and sum(r[6] == "oracle" for r in result) == 15, "panel")
    output = "panel-task1.tsv" if args.task1_manifest else "panel.tsv"
    with (ports.OUT / output).open("w") as f:
        writer = csv.writer(f, delimiter="\t", lineterminator="\n")
        writer.writerow(
            "scope n64 ps1 n_words p_words shape rank margin effects n_jal p_jal mapped agree paired events nonempty v0".split()
        )
        writer.writerows(result)
    print("paired, events, nonempty, v0", *map(sum, list(zip(*result))[-4:]))
