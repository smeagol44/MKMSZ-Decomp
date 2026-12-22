"""Media-free checks for the floor record tools."""
import struct
import unittest

from floor_records import FLOOR, TABLE, Trace, combine, floors, number, points
from traces.combat.trace_floor_contact import after_stale_store, outline, regions, swap

BASE = 0x80010000


def record(inside, after=(0, 0)):
    data = struct.pack(">3iI", 100, 200, 300, len(inside))
    return (data + b"".join(struct.pack(">4h", *p, 0, 0) for p in (*inside, after))).ljust(FLOOR, b"\0")


def load(rt, base, offset):
    return 0x8C000000 | base << 21 | rt << 16 | offset & 0xFFFF


def store(rt, base, offset):
    return load(rt, base, offset) | 0x20000000


def trace(*words):
    code = {BASE + 4 * i: word for i, word in enumerate((*words, 0x03E00008, 0))}
    found = Trace(code, BASE, BASE + 4 * len(code))
    found.run({})
    return found


TABLE_LOAD = (0x3C020000 | (TABLE + 0x8000) >> 16, load(2, 2, TABLE))         # lui v0; lw v0


class RecordTests(unittest.TestCase):
    def test_points_and_the_entry_after_them(self):
        inside = [(-40, 0), (0, 3), (25, -1)]
        data = record(inside, (5, 9))
        self.assertEqual(points(data), (inside, (5, 9)))
        self.assertEqual(outline(data), inside)

    def test_floor_table_follows_the_blocks(self):
        rows = [record([(0, 0), (8, 0)]), record([(1, 0), (9, 0)])]
        data = struct.pack(">2I", 0x112233, 2) + bytes(120) + struct.pack(">I", 2) + b"".join(rows)
        self.assertEqual(floors(data), rows)

    def test_unlikely_count_is_refused(self):
        with self.assertRaises(ValueError):
            points(bytes(FLOOR))


class TraceTests(unittest.TestCase):
    def test_direct_store(self):
        self.assertEqual({s[1:] for s in trace(*TABLE_LOAD, store(0, 2, 0x94)).stores}, {(4, 0x94)})

    def test_row_index_drops_out(self):
        # v1 = a0 * 0xB8, then a store at +0C of that row
        words = (0x24030000 | FLOOR, 0x00830018, 0x00001812, 0x00431021, store(0, 2, 0xC))
        self.assertEqual({s[2] for s in trace(*TABLE_LOAD, *words).stores}, {0xC})

    def test_unknown_offset_is_reported(self):
        self.assertEqual({s[2] for s in trace(*TABLE_LOAD, 0x00441021, store(0, 2, 0)).stores}, {None})

    def test_pointer_kept_in_memory_is_an_escape(self):
        self.assertEqual(len(trace(*TABLE_LOAD, store(2, 5, 0)).escapes), 1)

    def test_negative_stack_offset(self):
        self.assertEqual(combine(("s", 0, ()), number(-24)), ("s", -24, ()))


class ContactProbeTests(unittest.TestCase):
    def image(self, *words):
        data = bytearray(0x28000)
        at = 0x800265E4 - 0x7FFFF400
        data[at:at + 4 * len(words)] = struct.pack(f">{len(words)}I", *words)
        return bytes(data)

    def test_later_read_call_and_address_are_found(self):
        leave = 0x03E00008, 0x27BD00D8
        self.assertEqual(after_stale_store(self.image(*leave)), (2, []))
        for word, kind in ((load(2, 29, 0x20), "read"), (0x0C000000, "call"), (0x27A40020, "stack address")):
            with self.subTest(kind):
                self.assertEqual([k for _, k in after_stale_store(self.image(word, 0, *leave))[1]], [kind])

    def test_actor_position_and_contact_kind(self):
        parts = regions(record([(-40, 0), (25, 0)]), 125, held=-1, index=7)
        self.assertEqual(struct.unpack_from(">i", parts[1], 0x2C)[0], 125 << 8)
        self.assertEqual(struct.unpack_from(">i", parts[1], 0xE8)[0], ~7)

    def test_swap_uses_the_recorded_widths(self):
        widths = {8: (8, 4), 9: (8, 4), 10: (8, 4), 11: (8, 4), 12: (12, 2), 13: (12, 2)}
        self.assertEqual(swap(bytes(range(7)), 8, widths), bytes((3, 2, 1, 0, 5, 4, 6)))


if __name__ == "__main__":
    unittest.main()
