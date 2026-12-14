"""Compare local raw RDRAM captures at one synchronized gameplay checkpoint."""

import argparse
import json
import struct
from pathlib import Path

from layout import digest, require, rows


def normalize(raw, order):
    require(len(raw) in (4 << 20, 8 << 20), "expected raw 4 or 8 MiB RDRAM")
    if order == "word-reversed":
        result = bytearray(len(raw))
        for i in range(4):
            result[i::4] = raw[3 - i :: 4]
        return result
    return raw


def chain(word, head):
    nodes = []
    while head:
        index, offset = divmod(head - 0x800EED80, 0x720)
        require(0 <= index < 65 and offset == 0, ("invalid controller", hex(head)))
        require(head not in nodes, ("cyclic controller chain", hex(head)))
        nodes.append(head)
        head = word(head)
    return nodes


def inspect(ram, stage):
    def word(addr, kind="I"):
        return struct.unpack_from(">" + kind, ram, addr - 0x80000000)[0]

    hashes = dict(
        reversed(line.split())
        for line in Path("config/matches.sha256").read_text().splitlines()
    )

    def verify(scope, name):
        (row,) = (
            r
            for r in rows("config/functions.tsv")
            if r["scope"] == scope and r["name"] == name
        )
        a, b = (int(row[f], 16) - 0x80000000 for f in ("start", "end"))
        require(
            digest(ram[a:b]) == hashes[scope + "/" + name],
            ("code identity", scope, name),
        )

    verify("global", "controller_dispatch")
    live = chain(word, word(0x80111EAC))
    free = chain(word, word(0x80111DC8))
    require(not set(live).intersection(free), "live controller on free list")
    result = dict(
        stage=stage,
        stage_id=word(0x8009A910),
        selector=word(0x802C18F8, "h"),
        inventory=[word(0x800A600C + 4 * i, "i") for i in range(10)],
        pickup_state=word(0x800C2558, "H"),
        script_bits=word(0x800EEB78),
        current=hex(word(0x802ECE20)),
        mode=word(0x802ECE2C, "h"),
        extra=word(0x802ECD44, "H"),
        count=word(0x802C1A86, "H"),
        free=list(map(hex, free)),
        live=[
            dict(
                addr=hex(a),
                entry=hex(word(a + 8)),
                type=hex(word(a + 0x6D8, "H")),
                wait=word(a + 0x6DA, "h"),
                action=hex(word(a + 0x6AA, "H")),
                actor=hex(word(a + 0x6E0)),
            )
            for a in live
        ],
    )
    if stage != "resident":
        scope = "overlay_" + stage
        verify(scope, stage + "_reset_pickups")
        (row,) = (r for r in rows("config/resets.tsv") if r["scope"] == scope)
        base = int(row["base"], 16)
        result["records"] = [
            dict(
                parameter=word(a + 20),
                callback=hex(word(a + 24)),
                collected=word(a + 44),
            )
            for a in range(base, base + 48 * int(row["count"]), 48)
        ]
    return result


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument(
        "stage",
        choices=["resident"] + [r["scope"][8:] for r in rows("config/resets.tsv")],
    )
    p.add_argument("captures", nargs="+", type=Path)
    p.add_argument("--order", choices=["big", "word-reversed"], default="big")
    args = p.parse_args()
    first = None
    for path in args.captures:
        snapshot = inspect(normalize(path.read_bytes(), args.order), args.stage)
        if first is None:
            first = snapshot
            print(json.dumps(first, indent=2))
        elif first != snapshot:
            changes = {k: v for k, v in snapshot.items() if v != first[k]}
            raise SystemExit(
                f"{path} differs from {args.captures[0]} in {json.dumps(changes)}"
            )
