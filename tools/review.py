"""Triage the frozen Task 5 output. A screening result never grants admission."""

import argparse, json
from collections import Counter, defaultdict
from pathlib import Path
import re
import struct
from census import JR_RA, signed, transfer
from layout import OUT, BASE, digest, layout, read_rom, require, rows
from frontier import identity, slice_at, write
from native import records
from scale import signatures


def balanced(words):
    # Require a matching stack delta, ra slot and one terminal return.
    if len(words) < 6 or words[-2] != JR_RA or words.count(JR_RA) != 1:
        return False
    for i, w in enumerate(words[:16]):
        size = -signed(w)
        if w >> 16 != 0x27BD or size <= 0 or size % 8:
            continue
        if [x for x in words if x >> 16 == 0x27BD] != [w, 0x27BD0000 + size]:
            continue
        if 0x27BD0000 + size not in words[-4:]:
            continue
        for save in words[i + 1 : i + 16]:
            if (
                save >> 16 == 0xAFBF
                and 0 <= signed(save) <= size - 4
                and save - 0x20000000 in words[-14:]
            ):
                return True
    return False


def sources(rom, regions):
    incoming = defaultdict(set)
    pointers = defaultdict(list)
    for r in regions:
        if r.role == "cpu":
            for pos in range(r.start, r.end, 4):
                pc = r.vma + pos - r.start
                w = struct.unpack_from(">I", rom, pos)[0]
                e = transfer(pc, w)
                if e and e[1] is not None:
                    incoming["global" if e[1] < BASE else r.name, e[1]].add(
                        (r.name, pc)
                    )
            start = r.end if r.name != "global" else 0x9B140
            end = (
                next(t.end for t in regions if t.start == start)
                if r.name != "global"
                else 0xB4FC0
            )
            for pos in range(start, end - 3, 4):
                a = struct.unpack_from(">I", rom, pos)[0]
                if 0x80000450 <= a < 0x80098270 or (
                    r.name != "global" and BASE <= a < BASE + r.end - r.start
                ):
                    pointers["global" if a < BASE else r.name, a].append(pos)
    return incoming, pointers


def boundary(r, words, incoming, pointers, anchors):
    scope, a = identity(r)
    pc = int(a, 16)
    end = pc + 4 * len(words)
    if any(
        s != scope or not pc <= site < end
        for t in range(pc + 4, end, 4)
        for s, site in incoming.get((scope, t), ())
    ):
        return "interior-transfer"
    if r["tier"] == "bounded":
        return "bounded"
    if balanced(words):
        return "frame"
    if words[-2] != JR_RA:
        return "open-review"
    if (scope, pc) in pointers and len(words) > 2:
        return "pointer-return"
    if (scope, pc) in anchors[0] and (scope, end) in anchors[1] and len(words) > 2:
        return "flanked-return"
    return "weak"


def screen(rom):
    regions = layout()[0]
    regs = {r.name: r for r in regions}
    incoming, pointers = sources(rom, regions)
    baseline = rows("experiments/task6_baseline.tsv")
    bounded = [r for r in baseline if r["tier"] == "bounded"]
    admitted = {
        (r["scope"], r["start"]): r for r in records() if r["status"] == "match"
    }
    queued = set(map(identity, baseline))
    prior = [r for k, r in admitted.items() if k not in queued]
    starts = {(r["scope"], int(r["start"], 16)) for r in prior}
    ends = {(r["scope"], int(r["end"], 16)) for r in prior}
    for r in bounded:
        pc = int(r["entry"], 16)
        starts.add((r["scope"], pc))
        ends.add((r["scope"], pc + int(r["bytes"])))
    winners = [r for r in baseline if r["best"] == "0"]
    counts = Counter(digest(slice_at(rom, regs, r)) for r in winners)
    known = signatures()
    for r in winners:
        scope, a = identity(r)
        body = slice_at(rom, regs, r)
        words = [w for w, in struct.iter_unpack(">I", body)]
        proof = boundary(r, words, incoming, pointers, (ends, starts))
        calls = set()
        access = Counter()
        widths = set()
        for w in words:
            op = w >> 26
            rs = w >> 21 & 31
            off = signed(w)
            if op == 3:
                calls.add(f"{0x80000000|((w&0x3ffffff)<<2):08X}")
            if op in (32, 33, 35, 36, 37, 40, 41, 43):
                width = {
                    32: "s8",
                    33: "s16",
                    35: "w",
                    36: "u8",
                    37: "u16",
                    40: "b",
                    41: "h",
                    43: "w",
                }[op]
                access[("load" if op < 40 else "store") + width] += 1
                if rs in range(4, 8) and op < 40:
                    widths.add(f"a{rs-4}{off:+x}/{width}")
            if op == 12 and rs in range(4, 8) and off in (-1, 255):
                widths.add(f"a{rs-4}&{w&65535:x}")
        record = admitted.get(identity(r))
        unit = record["unit"] if record else "-"
        if record:
            require(int(record["end"], 16) - int(a, 16) == len(body), record)
            require(
                proof not in ("weak", "open-review", "interior-transfer"), (a, proof)
            )
        yield (
            *identity(r),
            r["bytes"],
            r["tier"],
            proof,
            unit,
            counts[digest(body)],
            ",".join(f"{n:X}" for n in pointers.get((scope, int(a, 16)), [])),
            ",".join(sorted(widths)),
            ",".join(f"{k}:{v}" for k, v in sorted(access.items())),
            ",".join(known.get(k, k).rstrip(";") for k in sorted(calls)),
        )


def draft_checks(folder, known, goal):
    """Flag conflicting guesses. Never infer a missing argument from stale registers."""
    files = json.loads((folder / "result.json").read_text())["files"]
    for name in ("best.c", "best.ld", "best.bin", "input.s"):
        require(digest((folder / name).read_bytes()) == files[name], (folder, name))
    require((folder / "best.bin").read_bytes() == goal, folder)
    text = (folder / "best.c").read_text()
    hits = []
    for target, args in re.findall(
        r"^\w+[ *]+func_([\dA-F]{8})\(([^()]*)\);", text, re.M
    ):
        if target not in known:
            continue
        old = known[target].split("(", 1)[1].split(")")[0]

        def count(s):
            return 0 if s.strip() in ("", "void") else 1 + s.count(",")

        if count(old) != count(args):
            hits.append(target + "/arity")
        elif args.count("*") != old.count("*"):
            hits.append(target + "/pointer")
        elif re.search(r"\b[su](8|16)\b", args):
            hits.append(target + "/narrow")
    return [
        folder.name,
        text.count("M2C_FIELD(") - 1,
        ",".join(hits),
        ",".join(sorted(set(re.findall(r"->(\w+)", text)))),
    ]


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("rom")
    p.add_argument("--baseline", type=Path)
    args = p.parse_args()
    rom = read_rom(args.rom)
    results = list(screen(rom))
    write(
        OUT / "review.tsv",
        "scope entry bytes tier evidence unit copies rom_pointers argument_register_uses accesses calls",
        results,
    )
    write(
        OUT / "review_decisions.tsv",
        "scope entry bytes tier evidence unit copies rom_pointers",
        ((*r[:7], r[7] or "-") for r in results),
    )
    print(Counter(r[4] for r in results), Counter(r[3] for r in results if r[5] != "-"))
    if args.baseline:
        require(
            (args.baseline / "live-all.tsv").read_bytes()
            == Path("experiments/task6_baseline.tsv").read_bytes(),
            "use frozen Task 5 sweep",
        )
        regs = {r.name: r for r in layout()[0]}
        known = signatures()
        write(
            OUT / "draft_checks.tsv",
            "identity raw_fields signature_flags shared_fields",
            (
                draft_checks(
                    args.baseline / (r[0] + "_" + r[1]),
                    known,
                    slice_at(rom, regs, dict(scope=r[0], entry=r[1], bytes=r[2])),
                )
                for r in results
            ),
        )
