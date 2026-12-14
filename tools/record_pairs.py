"""Align stock pickup tables and test callback correspondence without emulation."""

import argparse
from collections import Counter
from pathlib import Path

from layout import BASE, OUT, digest, layout, read_rom, require, rows
from native import records
from ports import OVR, PS, load_ps, words


# Compare all fields except the callback and presentation pointers.
def fields(record):
    require(len(record) == 12, "truncated pickup")
    return record[:6] + record[7:10] + record[11:]


def locate(table, image):
    """Find the only word-aligned match of the complete ordered table."""
    length = 12 * len(table)
    matches = [
        i
        for i in range(0, len(image) - length + 1)
        if image[i] == table[0][0]
        and all(
            fields(rec) == fields(image[i + 12 * j : i + 12 * j + 12])
            for j, rec in enumerate(table)
        )
    ]
    require(len(matches) == 1, ("record table ambiguity", matches))
    return matches[0]


def jal(target):
    return 0x0C000000 | ((target & 0x0FFFFFFF) >> 2)


def same_body(n64, ps):
    """Allow only two observed JAL substitutions. No other normalization."""
    mapped = {jal(0x80075448): jal(0x8004C0B0), jal(0x80064C18): jal(0x800846E4)}
    return (
        len(n64) == len(ps)
        and n64[-2:] == (0x03E00008, 0)
        and all(mapped.get(a, a) == b for a, b in zip(n64, ps))
    )


def bridge(n, p):
    # Incoming manager arguments and controller stores at the two launches.
    for code, base, call, manager, table, offset, clone in [
        (n, BASE, 0x802ED374, 0x80038ACC, 0x802F1EA8, 0x6F4, 0x8002830C),
        (p, OVR, 0x801315DC, 0x8005499C, 0x80136780, 0x3F4, 0x8003846C),
    ]:
        pos = (call - base) // 4

        def pair(reg, addr):
            return (
                0x3C000000 | (reg << 16) | ((addr + 32768) >> 16),
                0x24000000 | (reg << 21) | (reg << 16) | (addr & 65535),
            )

        setup = code[pos - 9 : pos + 2]
        require(
            setup[:3].count(0x24040015) == 1
            and setup[3:]
            == (
                *pair(5, manager),
                0x2402000A,
                0xAC620000 | offset,
                *pair(2, table),
                jal(clone),
                0xAC620000 | (offset + 4),
            ),
            "manager launch",
        )
    # Both loop back five words after decrementing by 8. The PS1 path
    # falls directly into the next global load. Only N64 calls the reset.
    a = (0x802ECFD8 - BASE) // 4
    b = (0x8013120C - OVR) // 4
    require(
        n[a : a + 3] == p[b : b + 3] == (0x2442FFF8, 0x0441FFFB, 0), "preceding loop"
    )
    require(n[a + 3 : a + 5] == (jal(0x802ED530), 0), "reset call")
    require(
        [w >> 16 for w in n[a + 5 : a + 9]]
        == [w >> 16 for w in p[b + 3 : b + 7]]
        == [0x3C02, 0x9442, 0x3C01, 0xAC20],
        "setup continuation",
    )
    left = n[(0x802ECE78 - BASE) // 4 : (0x802ED530 - BASE) // 4]
    right = p[(0x801310C0 - OVR) // 4 : (0x80131790 - OVR) // 4]
    for seq, clone, total in [(left, 0x8002830C, 26), (right, 0x8003846C, 25)]:
        require(
            sum(w >> 26 == 3 for w in seq) == total and seq.count(jal(clone)) == 15,
            "Bridge setup call profile",
        )
    print("Bridge launchers 802ECE78 / 801310C0, reset call only on N64 at loop exit")


def report(rom, archive):
    exe, overlays = load_ps(archive)
    regions = {r.name: r for r in layout()[0]}
    extents = {
        (r["scope"], int(r["start"], 16)): int(r["end"], 16) - int(r["start"], 16)
        for r in records()
        if r["status"] == "match"
    }
    counts = Counter()
    pairs = {}
    lines = ["scope\tn64\tps1\trecords\tcomparison"]
    for row in rows("config/resets.tsv"):
        scope = row["scope"]
        reg = regions[scope]
        data = overlays["OVERLAYS/" + scope[8:].upper() + ".OVR"]
        require(digest(data) == row["ps_sha256"], scope)
        image = words(data, "<")
        start = reg.start + int(row["base"], 16) - reg.vma
        table = [
            words(rom[j : j + 48], ">")
            for j in range(start, start + 48 * int(row["count"]), 48)
        ]
        index = locate(table, image)
        found = OVR + 4 * index
        require(
            found
            == (0x80136780 if scope == "overlay_bridge" else int(row["ps_base"], 16)),
            scope,
        )
        print(scope, hex(found), len(table))
        if scope == "overlay_bridge":
            bridge(words(rom[reg.start : reg.end], ">"), image)
        for j, rec in enumerate(table):
            x, y = rec[6], image[index + 12 * j + 6]
            owner = "global" if x < BASE else scope
            key = owner, x
            require(
                pairs.setdefault(key, y) == y and y % 4 == 0, "inconsistent callback"
            )
            counts[key] += 1
            target = regions[owner]
            a = target.start + x - target.vma
            blob, b = (exe, y - PS) if owner == "global" else (data, y - OVR)
            size = extents[key]
            require(0 <= b <= len(blob) - size, "callback outside image")
            identical = same_body(
                words(rom[a : a + size], ">"), words(blob[b : b + size], "<")
            )
            if counts[key] == 1:
                lines.append((key, y, "mapped_calls" if identical else "record_role"))
    result = [lines[0]] + [
        f"{k[0]}\t{k[1]:08X}\t{y:08X}\t{counts[k]}\t{status}"
        for k, y, status in sorted(lines[1:])
    ]
    OUT.mkdir(exist_ok=True)
    (OUT / "record_pairs.tsv").write_text("\n".join(result) + "\n")
    print(
        sum(counts.values()),
        "records",
        len(counts),
        "pairs",
        Counter(r[2] for r in lines[1:]),
    )


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("rom")
    parser.add_argument("archive", type=Path)
    args = parser.parse_args()
    report(read_rom(args.rom), args.archive)
