"""Independent second pass over scoped N64 flow and MythologyKombat-seeded PSXRecomp extents."""

import argparse
import struct
from collections import Counter, defaultdict
from dataclasses import dataclass

from rapidfuzz.distance import Levenshtein

from census import transfer, fmt
from layout import DELTA, OUT, read_rom, require, rows
from ports import PS, load_ps


@dataclass
class Features:
    shape: bytes
    effects: Counter
    literals: Counter
    control: Counter
    calls: set


def features(words):
    shape, memory, constants, flow, calls = [], Counter(), Counter(), Counter(), set()
    for w in words:
        if not w:
            continue
        op, rs, rt, imm = w >> 26, w >> 21 & 31, w >> 16 & 31, w & 65535
        edge = transfer(0x80000000, w)
        if edge:
            kind, dest, _, _ = edge
            flow[kind, kind == "branch" and dest <= 0x80000000] += 1
            if kind == "call":
                calls.add(dest)
        if 32 <= op <= 47 and rs not in (0, 28, 29) and imm < 0x800:
            # Compare direction, width and offset. Shifted fields are only partial evidence.
            memory[op, imm] += 1
        if (op in (9, 13) and not rs) or op in (10, 11, 12, 14):
            constants[imm] += 1
        shape.append(64 + (w & 63) if not op else op - 16 if 20 <= op <= 23 else op)
    return Features(bytes(shape), memory, constants, flow, calls)


def dice(a, b):
    return 2 * sum((a & b).values()) / (a.total() + b.total())


def score(a, b, anchors):
    parts = [(4, Levenshtein.normalized_similarity(a.shape, b.shape))]
    for name, weight in (("effects", 2), ("literals", 2), ("control", 1)):
        x, y = getattr(a, name), getattr(b, name)
        if x or y:
            parts.append((weight, dice(x, y)))
    known = {anchors[t] for t in a.calls if t in anchors}
    shared = len(known & b.calls)
    if known:
        parts.append((2, shared / len(known)))
    return sum(w * s for w, s in parts) / sum(w for w, _ in parts), shared


def rerank(rom, exe):
    existing = {
        int(r["n64"], 16): int(r["ps1"], 16)
        for r in rows(OUT / "candidates.tsv")
        if r["scope"] == "global"
    }
    # Do not consult the Wiki pair answers when ranking.
    left, right = {}, {}
    for r in rows(OUT / "entries.tsv"):
        pc = int(r["entry"], 16)
        if r["scope"] != "global" or pc >= 0x8007CBD0 or int(r["shared_bytes"]):
            continue
        body = []
        for interval in r["ranges"].split(","):
            a, b = (int(x, 16) for x in interval.split("-"))
            body.extend(struct.unpack_from(f">{(b-a)//4}I", rom, a - DELTA))
        left[pc] = features(body)
    for r in rows(OUT / "psx.tsv"):
        pc, size = int(r["addr"], 0), int(r["size"])
        if r["confidence"] != "data" and 0x80015EC0 <= pc < 0x80090E68 and size and size % 4 == 0:
            right[pc] = features(struct.unpack_from(f"<{size//4}I", exe, pc - PS))
    # Shortlist by non-NOP length and opcode edit similarity before costlier feature comparisons.
    choices, reverse = defaultdict(list), defaultdict(list)
    for pc, a in left.items():
        n = len(a.shape)
        if n < 9:
            continue
        pool = [
            (Levenshtein.normalized_similarity(a.shape, b.shape), q)
            for q, b in right.items()
            if 0.60 * n <= len(b.shape) <= 1.55 * n
        ]
        for _, q in sorted(pool, reverse=True)[:20]:
            value, shared = score(a, right[q], existing)
            choices[pc].append((value, q, shared))
            reverse[q].append((value, pc))
    result = ["n64\tps1\tscore\tmargin\tshared_calls\tstatus\tbaseline"]
    best = {}
    for pc, options in sorted(choices.items()):
        if len(options) < 2:
            continue
        (value, q, shared), (second, _, _) = sorted(options, reverse=True)[:2]
        rev = sorted(reverse[q], reverse=True)
        gap = min(value - second, value - max((v for v, p in rev if p != pc), default=0))
        status = "review"
        if (
            value >= 0.68
            and gap >= 0.06
            and rev[0][1] == pc
            and (value >= 0.80 or shared or len(left[pc].shape) >= 48)
        ):
            status = "candidate"
            best[pc] = q
        result.append(
            f"{fmt(pc)}\t{fmt(q)}\t{value:.4f}\t{gap:.4f}\t{shared}\t{status}\t{fmt(existing.get(pc))}"
        )
    (OUT / "refined.tsv").write_text("\n".join(result) + "\n")
    references = {int(r["n64"], 16): int(r["ps1"], 16) for r in rows("config/wiki_pairs.tsv")}
    for name, pairs in (("baseline", existing), ("second pass", best)):
        print(
            name,
            len(pairs),
            "Wiki agreements",
            sum(pairs.get(a) == b for a, b in references.items()),
            "conflicts",
            sum(a in pairs and pairs[a] != b for a, b in references.items()),
        )
    print(
        "baseline corroborated",
        sum(existing.get(p) == q for p, q in best.items()),
        "new",
        len(best.keys() - existing.keys()),
        "changed",
        sum(existing[p] != best[p] for p in best.keys() & existing.keys()),
    )
    require(all(q in right for q in best.values()), "invalid target")
    require(
        sum(best.get(a) == b for a, b in references.items()) >= 16
        and not any(a in best and best[a] != b for a, b in references.items()),
        "Wiki regression",
    )


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("rom")
    parser.add_argument("archive")
    args = parser.parse_args()
    rerank(read_rom(args.rom), load_ps(args.archive)[0])
