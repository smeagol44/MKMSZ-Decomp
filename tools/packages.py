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


def encode(data):
    """Greedy LZW in the stock code order. Returns the stream up to the last
    whole byte holding the end code, with zero bits after it.

    The stream starts with a reset. When all 4096 slots are taken, the next
    unmatched string emits its prefix and a reset instead of a new entry."""
    single = {bytes([i]): i for i in range(256)}
    codes, table, free, w = [256], dict(single), 258, b""
    for b in data:
        wc = w + bytes([b])
        if wc in table:
            w = wc
            continue
        codes.append(table[w])
        if free == 4096:
            codes.append(256)
            table, free = dict(single), 258
        else:
            table[wc] = free
            free += 1
        w = bytes([b])
    if w:
        codes.append(table[w])
    codes.append(257)
    # Pack with the decoder's width schedule (early change after its append).
    value = nbits = 0
    width, size, pending = 9, 258, False
    for code in codes:
        value = value << width | code
        nbits += width
        if code == 256:
            width, size, pending = 9, 258, False
            continue
        if pending:
            size += 1
            if size == (1 << width) - 1 and width < 12:
                width += 1
        pending = True
    pad = -nbits % 8
    return len(data).to_bytes(4, "big") + (value << pad).to_bytes((nbits + pad) // 8, "big")


def audit(rom):
    for r in rows("config/files.tsv"):
        if r["flag"] != "1":
            continue
        blob = rom[int(r["start"], 16) : int(r["end"], 16)]
        decoded, used, resets, width, special = decode(blob)
        again = encode(decoded)
        tail = blob[len(again):]
        yield r["id"], len(blob), len(decoded), len(
            blob
        ) - used, resets, width, special, decoded.count(b"\x03\xe0\x00\x08"), int(
            again == blob[: len(again)]
        ), int(not any(tail))


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("rom")
    report = list(audit(read_rom(p.parse_args().rom)))
    write(
        OUT / "packages.tsv",
        "id stored decoded trailing_bytes resets max_width special_codes raw_jr_ra reencoded zero_tail",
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
    print(
        sum(r[8] for r in report),
        "streams re-encode to identical stored bytes;",
        sum(r[8] and r[9] for r in report),
        "also have an all-zero tail",
    )
