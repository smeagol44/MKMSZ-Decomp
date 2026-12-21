"""Invented symbols, instructions, and bank layouts. No external media needed."""

import struct
import tempfile
import unittest
from pathlib import Path

from layout import BASE, Region
from midway_archive import Body, candidates, compare, inputs, ordered, procedures, references


def pack(*code):
    return struct.pack(f">{len(code)}I", *code)


def body(pc, code, reloc=(), pairs=()):
    return Body("trial.o", "trial.c", "trial", pc, code, reloc or (0,) * len(code), pairs)


def jal(dest):
    return 0x0C000000 | ((dest >> 2) & 0x3FFFFFF)


class ArchiveTests(unittest.TestCase):
    def test_pin_before_parsing(self):
        with tempfile.TemporaryDirectory() as root:
            path = Path(root) / "fake"
            path.write_bytes(b"this is not a tar file")
            with self.assertRaisesRegex(ValueError, "Trilogy archive"):
                inputs(path)

    def test_debug_static_extent_not_next_public_symbol(self):
        # One file, one local procedure and its end. No ELF symbol sizes.
        image = bytearray(256)
        fields = [0] * 23
        fields[5:9] = 1, 0, 2, 168
        fields[13:19] = 12, 192, 0, 0, 1, 96
        struct.pack_into(">HH23I", image, 0, 0x7009, 0, *fields)
        struct.pack_into(">6I", image, 96, 0, 0, 0, 12, 0, 2)
        struct.pack_into(">3I", image, 168, 7, 20, 14 << 26 | 1 << 21)
        struct.pack_into(">3I", image, 180, 7, 48, 8 << 26 | 1 << 21)
        image[192:204] = b"test.c\0work\0"
        self.assertEqual(list(procedures(image, 0)), [(20, 48, "test.c", "work")])
        image[191] = 1  # stEnd no longer references the procedure.
        with self.assertRaisesRegex(ValueError, "missing stEnd"):
            list(procedures(image, 0))

    def test_relocation_mask_and_signed_low_half(self):
        obj = body(
            0x80000010, (0x3C068001, jal(0x80001000), 0x24C6FFFC, 15), (5, 4, 6, 0), ((0, 2),)
        )
        code = (0x3C068003, jal(0x80001200), 0x24C68000, 15)
        self.assertTrue(obj.agrees(code))
        self.assertEqual(list(references(obj, code)), [0x80001200, 0x80028000])
        for i, mask in enumerate((1 << 16, 1 << 26, 1 << 21, 1)):
            altered = list(code)
            altered[i] ^= mask
            self.assertFalse(obj.agrees(altered))
        self.assertFalse(obj.agrees(code[:-1]))

    def test_bank_identity_and_no_cross_bank_seed(self):
        obj = body(0x80001100, (1, 2, 3, 4))
        banks = [Region(0, 16, "cpu", "overlay_a"), Region(16, 32, "cpu", "overlay_b")]
        rom = pack(*obj.code)
        self.assertEqual(
            set(dict(candidates(obj, rom + rom, banks))), {("overlay_a", BASE), ("overlay_b", BASE)}
        )
        self.assertFalse(list(candidates(obj, pack(0, 0, 1, 2, 3, 4, 0, 0), banks)))

    def test_graph_disambiguates_wrappers(self):
        first, second = 0x80010100, 0x80010200
        a, b = ("global", 0x80020100), ("global", 0x80020200)
        src = 0x80010400
        obj = body(src, (jal(first), 0), (4, 0))
        x, y = ("global", 0x80020500), ("global", 0x80020600)
        bodies = {src: obj, first: body(first, (1, 2)), second: body(second, (3, 4))}
        hits = {
            first: {a: (1, 2)},
            second: {b: (3, 4)},
            src: {x: (jal(a[1]), 0), y: (jal(b[1]), 0)},
        }
        result = {key: status for _, key, *_, status in compare(bodies, hits, [])}
        self.assertEqual((result[x], result[y]), ("graph", "conflict"))
        # Duplicating the callee pattern removes its independent support.
        hits[first][b] = hits[first][a]
        result = {key: status for _, key, *_, status in compare(bodies, hits, [])}
        self.assertEqual((result[x], result[y]), ("ambiguous", "ambiguous"))

    def test_data_evidence_excludes_self(self):
        a, b = 0x80001000, 0x80001100
        first, second = ("global", 0x80002000), ("global", 0x80002100)
        other = ("global", 0x80002200)
        code = (0x3C028011, 0x8C420050)
        x, y = (0x3C028022, 0x8C420008), (0x3C028022, 0x8C420010)
        bodies = {pc: body(pc, (*code, pc), (5, 6, 0), ((0, 1),)) for pc in (a, b)}
        hits = {a: {first: (*x, a)}, b: {second: (*x, b), other: (*y, b)}}
        result = {
            key: (support, status)
            for _, key, _, support, _, status in compare(
                bodies, hits, [range(0x80110000, 0x80110100)]
            )
        }
        self.assertEqual(result[first], (0, "unique"))
        self.assertEqual(result[second], (1, "data"))
        self.assertEqual(result[other], (0, "conflict"))

    def test_order_preserves_internal_transfer(self):
        pc = 0x80040000
        bodies = {pc: body(pc, (jal(pc + 8), 0), (4, 0)), pc + 8: body(pc + 8, (1, 2))}
        regions = [Region(0, 16, "cpu", "overlay_test")]
        self.assertEqual(
            ordered(bodies, pc, 2, pack(jal(BASE + 8), 0, 1, 2), regions),
            ("overlay_test", BASE, 16),
        )
        with self.assertRaisesRegex(ValueError, "internal reference"):
            ordered(bodies, pc, 2, pack(jal(BASE + 12), 0, 1, 2), regions)
