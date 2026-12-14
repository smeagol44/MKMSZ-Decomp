"""Analyze stock flag-1 packages in memory. No decoded files are written."""

import argparse
import struct
from collections import Counter
from layout import OUT, read_rom, require, rows
from frontier import write


def decode(blob, limit=0x800000):
    # 8007C620 reads the first compressed word at +4. 8007C938
    # widens after incrementing next_free to (1 << width) - 1.
    size = int.from_bytes(blob[:4], "big")
    require(len(blob) >= 6 and size <= limit, "bad package size")
    base = [bytes([i]) for i in range(256)] + [None, None]
    table = base.copy()
    width = 9
    bits = 32
    data = bytearray()
    prev = None
    resets = peak = special = 0
    while True:
        require(bits + width <= len(blob) * 8, "missing end code")
        i, offset = divmod(bits, 8)
        n = (offset + width + 7) // 8
        code = (int.from_bytes(blob[i : i + n], "big") >> (8 * n - width - offset)) & (
            (1 << width) - 1
        )
        bits += width
        peak = max(peak, width)
        if code == 257:
            break
        if code == 256:
            table = base.copy()
            width = 9
            prev = None
            resets += 1
            continue
        if code == len(table) and prev:
            phrase = prev + prev[:1]
            special += 1
        else:
            require(code < len(table), "forward reference")
            phrase = table[code]
        require(len(data) + len(phrase) <= size, "package overflow")
        data.extend(phrase)
        if prev is not None:
            require(len(table) < 4096, "dictionary overflow")
            table.append(prev + phrase[:1])
            if len(table) == (1 << width) - 1 and width < 12:
                width += 1
        prev = phrase
    require(len(data) == size, "package length mismatch")
    return data, (bits + 7) // 8, resets, peak, special


def audit(rom):
    for r in rows("config/files.tsv"):
        if r["flag"] != "1":
            continue
        blob = rom[int(r["start"], 16) : int(r["end"], 16)]
        decoded, used, resets, width, special = decode(blob)
        yield r["id"], len(blob), len(decoded), len(
            blob
        ) - used, resets, width, special, decoded.count(b"\x03\xe0\x00\x08")


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("rom")
    report = list(audit(read_rom(p.parse_args().rom)))
    write(
        OUT / "packages.tsv",
        "id stored decoded trailing_bytes resets max_width special_codes raw_jr_ra",
        report,
    )
    print(
        len(report),
        "packages",
        sum(r[1] for r in report),
        "stored",
        sum(r[2] for r in report),
        "decoded",
        Counter(r[5] for r in report),
    )
