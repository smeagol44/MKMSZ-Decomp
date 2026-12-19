"""Check stock active-slot scans and the two unclaimed alignment gaps."""
import argparse

from engine_contracts import Probe
from layout import DELTA, read_rom, require

STATE = 0x80300000
SLOTS = 0x80301000
TABLE = 0x80302000
ENTRIES = 0x80303000
OUT = 0x80304000
ENABLED = 0x800A7F88
DEPTH = 0x800A8048
LIMIT = 0x800A8014
COUNT_ID, LIST_IDS, COUNT_KEY, LIST_KEYS = 0x80081410, 0x800814C8, 0x800815B4, 0x8008166C
# Active flag, signed sequence number, 32-bit key.
ROWS = (
    (False, 3, 0x12340001),
    (True, 3, 0x12340001),
    (True, 1, 0xFEDC0001),
    (True, 3, 0xFEDC0001),
    (False, 4, 0x87650001),
    (True, 1, 0x87650001),
    (True, -2, 0x12340001),
)


def check_layout(rom):
    for start, end in ((0x80081404, COUNT_ID), (0x80081758, 0x80081760)):
        require(rom[start - DELTA:end - DELTA] == bytes(end - start), "alignment gap")
    for entry in (COUNT_ID, LIST_IDS, COUNT_KEY, LIST_KEYS):
        require(entry.to_bytes(4, "big") not in rom, "unexpected literal entry address")
    for a, b, size, offsets in ((COUNT_ID, COUNT_KEY, 184, [8, 0x74]),
                                (LIST_IDS, LIST_KEYS, 236, [0x74, 0xA4])):
        def word(pos):
            return rom[pos - DELTA:pos - DELTA + 4]
        require([i for i in range(0, size, 4) if word(a+i) != word(b+i)] == offsets,
                "pair differences")


def check(rom):
    check_layout(rom)
    p = Probe(rom)
    p.put(0x800BA54C, STATE)
    p.put(STATE + 0x0C, TABLE)
    p.put(TABLE + 0x20, ENTRIES)
    p.put(STATE + 0x18, SLOTS)
    p.put(0x800BCE08, 6)
    p.put(ENTRIES + 3*16 + 12, 1)
    p.put(DEPTH, 1)  # Nested exclusion avoids hardware mask changes.
    for i, (active, number, key) in enumerate(ROWS):
        addr = SLOTS + 24*i
        p.put(addr, 0x80 if active else 0x40, 1)
        p.put(addr + 2, number & 0xFFFF, 2)
        p.put(addr + 8, key)

    def query(entry, arg, expected, output=(), gated=False):
        p.fill(OUT - 4, 4*(len(ROWS) + 2), 0xA5)
        result, _, writes = p.run(entry, args=(arg,), watch=(DEPTH, DEPTH + 4))
        require(result == expected, ("result", hex(entry), hex(arg)))
        require(p.get(DEPTH) == 1 and writes == ([] if gated else [0, 1, 2, 3]),
                "interrupt nesting")
        words = [p.get(OUT + 4*i) for i in range(-1, len(ROWS) + 1)]
        require(words == [0xA5A5A5A5] + list(output) + [0xA5A5A5A5]*(len(ROWS) + 1 - len(output)),
                "list contents and guards")

    p.put(ENABLED, 1)
    for limit, n in ((7, 5), (7, 0), (0, 5), (7, 2), (4, 5), (7, 7)):
        p.put(LIMIT, limit)
        p.put(STATE + 4, n, 1)
        rows = [row for row in ROWS[:limit] if row[0]][:n]
        ids = [row[1] & 0xFFFFFFFF for row in rows]
        keys = [row[2] for row in rows]
        query(COUNT_ID, 3, ids.count(3))
        query(COUNT_KEY, 0xFEDC0001, keys.count(0xFEDC0001))
        for entry, values in ((LIST_IDS, ids), (LIST_KEYS, keys)):
            distinct = list(dict.fromkeys(values))
            query(entry, OUT, len(distinct), distinct)
    for index in (0xFFFFFFFF, 6, 1):  # Negative, beyond table, missing entry.
        query(COUNT_ID, index, 0, gated=True)
    p.put(ENABLED, 0)
    query(COUNT_ID, 3, 2)
    query(COUNT_KEY, 0xFEDC0001, 0, gated=True)
    query(LIST_IDS, OUT, 0, gated=True)
    query(LIST_KEYS, OUT, 0, gated=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    check(read_rom(parser.parse_args().rom))
    print("Verified 31 stock active queries, both pairs and the unclaimed gaps.")
