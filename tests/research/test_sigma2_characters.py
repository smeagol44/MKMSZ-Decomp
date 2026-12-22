"""Media-free checks for the pure decoders of tools/sigma2_characters.py. The
ROM-backed parts run through ``python3 tools/sigma2_characters.py ROM``."""

import struct
import unittest

from sigma2_characters import (KIND_TABLES, STRIKE_LOW, STRIKES, Image, combo_alternatives,
                               combo_graph, combo_rows, fixed, packed, packed_name,
                               special_records, strike_record, strike_table)

BASE = 0x800A0000


class Memory(Image):
    """Sparse image: the decoders only read halfwords, words and bytes."""

    def __init__(self):
        self.data = {}

    def put(self, addr, code, *values):
        for i, b in enumerate(struct.pack(f">{len(values)}{code}", *values)):
            self.data[addr + i] = b

    def get(self, addr, code):
        size = struct.calcsize(code)
        return struct.unpack(">" + code, bytes(self.data.get(addr + i, 0) for i in range(size)))[0]


def combo(m, addr, window, animation=0x1003, timing=0x0203, strike=0, link=14):
    m.put(addr, "H", window, animation, timing, 0x1002, strike, 0)
    m.put(addr + 12, "I", link)


class SpecialRecordTest(unittest.TestCase):
    def record(self, m, addr, right, left):
        m.put(addr, "H", 0x20, 0x20)
        m.put(addr + 4, "I", 1, 0x80001000, 0x80002000)
        m.put(addr + 0x10, "H", 20, *right, *[0] * (6 - len(right)), *left, *[0] * (7 - len(left)))

    def test_lists_split_by_facing_and_stop_at_zero_mask(self):
        m = Memory()
        self.record(m, BASE, (9, 7), (8, 7))
        self.record(m, BASE + 0x2C, (8, 8, 9), (9, 9, 8))
        rows = special_records(m, BASE)
        self.assertEqual(len(rows), 2)
        self.assertEqual((rows[0]["limit"], rows[0]["right"], rows[0]["left"]), (20, [9, 7], [8, 7]))
        self.assertEqual((rows[0]["mode"], rows[0]["test"], rows[0]["entry"]), (1, 0x80001000, 0x80002000))
        self.assertEqual(rows[1]["addr"], BASE + 0x2C)

    def test_sequence_without_terminator_is_refused(self):
        m = Memory()
        self.record(m, BASE, (9,) * 6, (8, 7))
        with self.assertRaises(ValueError):
            special_records(m, BASE)


class ComboTest(unittest.TestCase):
    def test_alternatives_end_at_window_bit(self):
        m = Memory()
        combo(m, BASE, 9, strike=0x0105, link=BASE + 0x40)
        combo(m, BASE + 16, 0x800C)
        rows = combo_alternatives(m, BASE)
        self.assertEqual([r["window"] for r in rows], [9, 12])
        self.assertEqual((rows[0]["event"], rows[0]["rate"], rows[0]["strike"], rows[0]["test"]), (3, 2, 1, 5))
        self.assertEqual([r["last"] for r in rows], [False, True])

    def test_missing_last_alternative_is_refused(self):
        m = Memory()
        for i in range(16):
            combo(m, BASE + 16 * i, 9)
        with self.assertRaises(ValueError):
            combo_alternatives(m, BASE)

    def test_graph_follows_records_but_not_processes_or_waits(self):
        m = Memory()
        combo(m, BASE, 0x8009, link=BASE + 0x20)
        combo(m, BASE + 0x20, 9, animation=0x1111, link=0x80050000)
        combo(m, BASE + 0x30, 0x8009, link=BASE)   # loops back to the first node
        graph = combo_graph(m, BASE)
        self.assertEqual(sorted(graph), [BASE, BASE + 0x20])
        rows = combo_rows({"combos": {"punch": {4: graph}}})
        self.assertEqual([r[-1] for r in rows], [f"{BASE + 0x20:08X}", "process 80050000", f"{BASE:08X}"])

    def test_packed_animation(self):
        self.assertEqual(packed(0x1305), (0, 0x13, 5))
        self.assertEqual(packed(0x8502), (1, 5, 2))
        self.assertEqual((packed_name(0x1305), packed_name(0x8502)), ("P13.5", "S5.2"))


class StrikeTest(unittest.TestCase):
    def test_record_fields(self):
        m = Memory()
        m.put(BASE, "h", 10, -90, 40, 20)
        m.put(BASE + 8, "H", 0x0801, 0x0F03, 0x0040, 0x0014)
        self.assertEqual(strike_record(m, BASE),
                         dict(addr=BASE, box=(10, -90, 40, 20), reaction=8, block=1,
                              damage=15, chip=3, flags=0x40, trailer=0x14))

    def test_table_ends_at_next_table_or_foreign_word(self):
        m = Memory()
        m.put(STRIKES, "I", BASE, BASE + 8)
        m.put(BASE, "I", *[STRIKE_LOW] * 3, 0x80000400)
        starts = {BASE, BASE + 8}
        self.assertEqual(len(strike_table(m, 0, starts)), 2)
        self.assertEqual(len(strike_table(m, 1, starts)), 1)
        self.assertEqual(strike_table(m, 2, starts), [])


class FormatTest(unittest.TestCase):
    def test_fixed_keeps_sign(self):
        self.assertEqual((fixed(0x1CCCC), fixed(-0x5A3D7)), ("0x1CCCC", "-0x5A3D7"))

    def test_kind_tables_have_supported_sizes(self):
        self.assertTrue(all(size in (1, 2, 4) for _, size in KIND_TABLES.values()))


if __name__ == "__main__":
    unittest.main()
