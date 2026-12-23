"""Media-free checks for Operation Sigma tooling (tools/sigma_engine.py,
tools/rename_function.py). The ROM-backed probes run through
``python3 tools/sigma_engine.py ROM PS1_ZIP``; these tests cover the pure
model, the instruction decoders on synthetic code and the rename guards."""

import struct
import tempfile
import unittest
from collections import namedtuple

import rename_function
from sigma_engine import NO, YES, RandomModel, strike_sites, xref

Region = namedtuple("Region", "name role start end vma")


def code(*words):
    return b"".join(struct.pack(">I", w) for w in words)


def lui(rt, imm):
    return 0x3C000000 | rt << 16 | imm


def itype(op, rs, rt, imm):
    return op << 26 | rs << 21 | rt << 16 | (imm & 0xFFFF)


class RandomModelTest(unittest.TestCase):
    def test_seed_uses_truncating_division(self):
        m = RandomModel(-7, 2)
        self.assertEqual(m.c, (-4) & 0xFFFF)  # -14 / 3 truncates toward zero

    def test_uniform_bounds_and_zero(self):
        m = RandomModel(0x1234, 0x5678)
        self.assertEqual(m.uniform(0), 0)
        values = {m.uniform(6) for _ in range(600)}
        self.assertEqual(values, set(range(1, 7)))

    def test_spread_is_symmetric_range(self):
        m = RandomModel(0x0101, 0x7F00)
        values = {m.spread(3) for _ in range(600)}
        self.assertEqual(values, set(range(-2, 4)))

    def test_permille_extremes(self):
        m = RandomModel(3, 5)
        self.assertTrue(all(m.permille(1000) == YES for _ in range(200)))
        self.assertTrue(all(m.permille(0) == NO for _ in range(200)))
        # Only the low halfword of the argument is compared.
        self.assertTrue(all(m.permille(0x10000) == NO for _ in range(50)))

    def test_word_publishes_product(self):
        m = RandomModel(11, 13)
        self.assertEqual(m.word(), m.product)


class DecoderTest(unittest.TestCase):
    def region(self, blob, vma=0x80001000):
        return [Region("global", "cpu", 0, len(blob), vma)]

    def test_xref_reads_writes_and_invalidation(self):
        target = 0x800BF2E4  # lui 0x800C, offset -0xD1C
        blob = code(
            lui(1, 0x800C),
            itype(0x24, 1, 2, -0xD1C),   # lbu v0: read, also clobbers v0 only
            itype(0x28, 1, 0, -0xD1C),   # sb zero: write
            itype(0x09, 0, 1, 5),        # addiu at, zero, 5: invalidates at
            itype(0x28, 1, 0, -0xD1C),   # not recognized any more
        )
        hits = xref(blob, {target: "lock"}, self.region(blob))[target]
        self.assertEqual([(pc, kind) for _, pc, kind in hits],
                         [(0x80001004, "read"), (0x80001008, "write")])

    def test_strike_sites_mode_from_delay_slot_or_before(self):
        jal = 0x0C000000 | (0x8002BA04 >> 2) & 0x3FFFFFF
        blob = code(
            itype(0x09, 0, 5, 1), 0, jal, 0,   # li a1, 1 two words before
            jal, itype(0x09, 0, 5, 0),         # li a1, 0 in the delay slot
            0, 0, 0, 0, 0, jal, 0,             # unknown
        )
        modes = [m for _, _, m in strike_sites(blob, regions=self.region(blob))]
        self.assertEqual(modes, [1, 0, None])


class RenameGuardTest(unittest.TestCase):
    def plan(self, rows):
        with tempfile.NamedTemporaryFile("w", suffix=".tsv", delete=False) as f:
            f.write("scope\tstart\tname\n")
            for r in rows:
                f.write("\t".join(r) + "\n")
        return rename_function.plan(f.name)

    def test_refuses_descriptive_source_name(self):
        with self.assertRaises(SystemExit):
            self.plan([("global", "80015E44", "another_seed")])

    def test_refuses_used_or_address_like_names(self):
        with self.assertRaises(SystemExit):
            self.plan([("global", "80006A84", "random_seed")])
        with self.assertRaises(SystemExit):
            self.plan([("global", "80006A84", "strike_80006A84")])

    def test_plans_unused_name(self):
        (scope, start, old, new, sha), = self.plan([("global", "80006A84", "sigma_probe_name")])
        self.assertEqual((old, new, len(sha)), ("enemy_act_roundhouse", "sigma_probe_name", 64))


if __name__ == "__main__":
    unittest.main()
