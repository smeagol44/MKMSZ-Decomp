"""Static diagnostic for O2 mismatches. Never used to admit a match."""

import argparse
import json
import struct
from collections import defaultdict
from pathlib import Path

import rabbitizer as rz
from elftools.elf.elffile import ELFFile
from rapidfuzz.distance import Levenshtein

from census import transfer, signed
from layout import OUT, digest, layout, read_rom, require
from tune import frame_size, distance

GPRS = "zero at v0 v1 a0 a1 a2 a3 t0 t1 t2 t3 t4 t5 t6 t7 s0 s1 s2 s3 s4 s5 s6 s7 t8 t9 k0 k1 gp sp fp ra".split()
VOLATILE = set(range(1, 16)) | {24, 25, 31}


def effects(w):
    ins = rz.Instruction(w)
    uses, defs = set(), set()
    for field, shift in (("Rs", 21), ("Rt", 16), ("Rd", 11)):
        r = (w >> shift) & 31
        if r and getattr(ins, "reads" + field)():
            uses.add(r)
        if r and getattr(ins, "modifies" + field)():
            defs.add(r)
    return uses, defs


def before(w, live):
    uses, defs = effects(w)
    return uses | (live - defs)


def analyze(body, start):
    code = {start + 4 * i: w for i, (w,) in enumerate(struct.iter_unpack(">I", body))}
    end = start + len(body)
    leaders = {start}
    edges = {}
    slots = defaultdict(list)
    for pc, w in code.items():
        ins = rz.Instruction(w)
        if w >> 21 & 31 == 29 and (ins.doesLoad() or ins.doesStore() or w >> 26 == 9):
            slots[signed(w)].append(
                [
                    f"{pc:08X}",
                    ins.getOpcodeName(),
                    (
                        GPRS[w >> 16 & 31]
                        if w >> 26 not in (49, 53, 57, 61)
                        else f"f{w>>16&31}"
                    ),
                ]
            )
        edge = transfer(pc, w)
        if edge:
            edges[pc] = edge
            kind, dst, delay, _ = edge
            leaders.add(pc + (4 if delay == "none" else 8))
            if kind in ("branch", "jump"):
                leaders.add(dst)
    blocks = {}
    for pc in sorted(leaders & code.keys()):
        pos = pc
        while pos in code and pos not in edges and (pos == pc or pos not in leaders):
            pos += 4
        kind, dst, delay, cont = edges.get(pos, ("fall", None, "none", True))
        stop = pos if kind == "fall" else min(end, pos + (4 if delay == "none" else 8))
        blocks[pc] = (pos, stop, kind, dst, delay, cont)

    # Reverse the slot only along paths that execute it. A delay slot may
    # independently start another block, so don't count block sizes as coverage.
    live = {pc: set() for pc in blocks}
    changed = True
    while changed:
        changed = False
        for pc in reversed(blocks):
            pos, stop, kind, dst, delay, cont = blocks[pc]
            fall = live.get(stop, set()) if cont else set()
            out = live.get(dst, set()) if kind in ("branch", "jump") else set()
            if kind in ("call", "jalr", "bal"):
                out = (fall - VOLATILE) | {4, 5, 6, 7, 29}
                if kind != "bal":
                    fall = set()
            if kind == "return":
                out = {2, 3, 29}
            if delay != "none" and pos + 4 in code:
                out = before(code[pos + 4], out)
                if delay == "always":
                    fall = before(code[pos + 4], fall)
            inn = out | fall
            for addr in reversed(range(pc, min(pos + 4, stop), 4)):
                inn = before(code[addr], inn)
            if inn != live[pc]:
                changed = True
                live[pc] = inn

    result = []
    for pc, (_, stop, kind, dst, delay, cont) in blocks.items():
        result.append(
            dict(
                pc=f"{pc:08X}",
                end=f"{stop:08X}",
                exit=kind,
                delay=delay,
                target=f"{dst:08X}" if dst is not None else None,
                continues=cont,
                live_in=[GPRS[r] for r in sorted(live[pc])],
                words=[code[a] for a in range(pc, stop, 4)],
            )
        )
    return dict(frame=frame_size(body), stack=dict(slots), blocks=result)


def shape(w):
    if w >> 26 == 3:
        return w
    return rz.Instruction(w).getOpcodeName()


def compare(a, b, start):
    rom, trial = analyze(a, start), analyze(b, start)
    x, y = rom["blocks"], trial["blocks"]

    # Monotone global alignment with a gap penalty equal to the number
    # of unmatched words. Calls retain their full destination.
    def sig(r):
        return [shape(w) for w in r["words"]]

    dp = {(0, 0): (0, None)}
    for i in range(len(x) + 1):
        for j in range(len(y) + 1):
            choices = []
            if i and j:
                cost = Levenshtein.distance(sig(x[i - 1]), sig(y[j - 1]))
                choices.append((dp[i - 1, j - 1][0] + cost, (i - 1, j - 1)))
            if i:
                choices.append((dp[i - 1, j][0] + len(x[i - 1]["words"]), (i - 1, j)))
            if j:
                choices.append((dp[i, j - 1][0] + len(y[j - 1]["words"]), (i, j - 1)))
            if choices:
                dp[i, j] = min(choices, key=lambda item: item[0])
    changes = []
    i, j = len(x), len(y)
    while i or j:
        u, v = dp[i, j][1]
        old = x[u] if u < i else {}
        new = y[v] if v < j else {}
        left, right = old.get("words", []), new.get("words", [])
        if left != right:
            k = next(
                (k for k, (p, q) in enumerate(zip(left, right)) if p != q),
                min(len(left), len(right)),
            )
            changes.append(
                dict(
                    rom=old.get("pc"),
                    trial=new.get("pc"),
                    first_word=k,
                    edits=Levenshtein.distance(left, right),
                    opcode_edits=Levenshtein.distance(
                        list(map(shape, left)), list(map(shape, right))
                    ),
                )
            )
        i, j = u, v
    for row in x + y:
        del row["words"]
    return dict(word_edits=distance(a, b), changes=changes[::-1], rom=rom, trial=trial)


def report(rom):
    regions = {r.name: r for r in layout()[0]}
    result = {}
    for row in json.loads((OUT / "functions-O2.json").read_text()):
        if row["exact"]:
            continue
        name = row["name"]
        start = int(row["start"], 16)
        r = regions[row["scope"]]
        off = r.start + start - r.vma
        with (OUT / "c" / (name + ".elf")).open("rb") as f:
            text = ELFFile(f).get_section_by_name(".text")
            trial = text.data()[: row["emitted"]]
            require(
                text["sh_addr"] == start and digest(trial) == row["sha256"],
                "rerun make mixed",
            )
        d = compare(rom[off : off + row["expected"]], trial, start)
        result[name] = d
        print(
            name,
            d["word_edits"],
            "edits, frames",
            d["rom"]["frame"],
            d["trial"]["frame"],
            "blocks",
            len(d["rom"]["blocks"]),
            len(d["trial"]["blocks"]),
            "changed pairs/gaps",
            len(d["changes"]),
        )
    (OUT / "divergence.json").write_text(json.dumps(result, indent=2) + "\n")


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("rom")
    report(read_rom(p.parse_args().rom))
