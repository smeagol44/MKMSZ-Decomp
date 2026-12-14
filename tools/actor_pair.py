"""Static cross-check of the existing fighter_alloc pair, including o32 argument slots."""

import argparse
from layout import DELTA, read_rom, rows, require
from ports import load_ps, PS, JR, words


def inspect(seq):
    # Compare fields and instruction order across different scheduling and
    # addresses. Stop at the first return including its delay slot.
    body = seq[: seq.index(JR) + 2]

    def access(op, base, reg, offset):
        return (op << 26) | (base << 21) | (reg << 16) | (offset & 65535)

    frame = -(body[0] & 0xFFFF) + 65536
    require(body[0] >> 16 == 0x27BD and frame == 48, "frame")
    calls = [i for i, w in enumerate(body) if w >> 26 == 3]
    require(len(calls) == 4, "call count")
    require(0x00E08021 in body[:10] and access(35, 16, 2, 0) in body[:12], "a3 base")
    require(
        access(35, 6, 2, 8) in body[: calls[0]]
        and access(35, 29, 5, frame + 16) in body[: calls[0]],
        "offset chain and fifth slot",
    )
    stores = [
        w & 65535
        for w in body[calls[2] :]
        if w >> 26 in (41, 43) and (w >> 21) & 31 == 16
    ]
    require(stores == [0x9E, 0x78, 0x64, 0x8C, 0x64], "actor updates")
    final = [w & 65535 for w in body[calls[3] + 2 :] if w >> 16 == 0xA460]
    require(len(final) == 1, "controller store")
    return len(body) * 4, final[0]


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("rom")
    parser.add_argument("ps1")
    args = parser.parse_args()
    r = next(
        r for r in rows("config/wiki_pairs.tsv") if r["reference"] == "fighter_alloc"
    )
    n = int(r["n64"], 16) - DELTA
    p = int(r["ps1"], 16) - PS
    for data, offset, order in [
        (read_rom(args.rom), n, ">"),
        (load_ps(args.ps1)[0], p, "<"),
    ]:
        length, field = inspect(words(data[offset : offset + 512], order))
        print(length, "bytes, final controller halfword at", hex(field))
