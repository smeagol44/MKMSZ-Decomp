import struct
import subprocess
import tempfile
import unittest
from pathlib import Path
from source_tree import source as unit_source

from benchmark import recover, split
from census import clone_setup
from divergence import analyze, compare
from record_pairs import locate, jal, same_body
from sdk import unambiguous


def code(*words):
    return struct.pack(f">{len(words)}I", *words)


class MatchingTests(unittest.TestCase):
    def test_relocations(self):
        hi = "    lui  $a1, 0x802F\n"
        lo = "    lw   $a0, -0x31E0($a1)\n"
        asm, labels = recover(hi + lo)
        self.assertEqual(labels, {"802ECE20": "D_802ECE20"})
        self.assertIn("%hi(D_802ECE20)", asm)
        self.assertIn("%lo(D_802ECE20)", asm)
        for barrier in ("jal func_80004500", "bnez $a0, .L0", ".L0:", "move $a1, $a0"):
            self.assertEqual(recover(hi + barrier + "\n" + lo)[1], {})

    def test_family_split(self):
        # Change registers, call targets and displacements without changing shape.
        self.assertEqual(
            split(code(0x24840004, 0x0C000001, 0)),
            split(code(0x24A50010, 0x0C008888, 0)),
        )

    def test_scheduled_argument(self):
        ins = {
            0: 0x3C05802F,
            4: 0x24040015,
            8: 0x24A5FDA8,
            12: 0x0C00A0C3,
            16: 0xAC6206F8,
        }
        self.assertEqual(clone_setup(ins, 12, set()), (0x802EFDA8, "0x15"))
        for pc in (4, 8, 12, 16):
            self.assertIsNone(clone_setup(ins, 12, {pc}))
        self.assertIsNone(clone_setup(ins | {16: 0x8C650004}, 12, set()))
        self.assertIsNone(clone_setup(ins | {4: 0x0C000000}, 12, set()))
        self.assertEqual(
            clone_setup(ins | {8: 0, 16: ins[8]}, 12, set()), (0x802EFDA8, "0x15")
        )

    def test_annulled_definition(self):
        # Taken slot defines t0. Fallthrough still needs the old t0.
        def live(op):
            body = code(op, 0x24080000, 0x01001021, 0x03E00008, 0)
            return analyze(body, 0)["blocks"][0]["live_in"]

        self.assertIn("t0", live(0x50800002))
        self.assertNotIn("t0", live(0x10800002))

    def test_stack_and_register_change(self):
        a = code(0x27BDFFE0, 0xAFA80014, 0x03E00008, 0x27BD0020)
        b = code(0x27BDFFE0, 0xAFA90014, 0x03E00008, 0x27BD0020)
        result = compare(a, b, 0)
        self.assertEqual(result["rom"]["frame"], 32)
        self.assertEqual(result["rom"]["stack"][20][0][-1], "t0")
        self.assertEqual(result["changes"][0]["first_word"], 1)
        self.assertEqual(result["changes"][0]["opcode_edits"], 0)
        self.assertEqual(result["word_edits"], 1)

    def test_calls_keep_their_destinations(self):
        a = code(0x0C000001, 0, 0x03E00008, 0)
        b = code(0x0C000003, 0, 0x03E00008, 0)
        self.assertEqual(compare(a, b, 0)["changes"][0]["opcode_edits"], 1)

    def test_record_identity(self):
        r = tuple(range(12))
        p = tuple(100 if i in (6, 10) else i for i in r)
        self.assertEqual(locate([r], (999,) + p), 1)
        with self.assertRaises(ValueError):
            locate([r], p + p)
        with self.assertRaises(ValueError):
            locate([r], p[:-1] + (999,))
        a = (jal(0x80075448), 0, 0x03E00008, 0)
        b = (jal(0x8004C0B0), 0, 0x03E00008, 0)
        self.assertTrue(same_body(a, b))
        self.assertFalse(same_body(a, a))
        self.assertFalse(same_body(a, b[:-1] + (1,)))

    def test_colliding_sdk_names(self):
        def hit(name, *addresses):
            return dict(name=name, size=32, addresses=list(addresses))

        x = hit("first", "80004000")
        self.assertEqual(unambiguous([x]), {("80004000", 32, "first")})
        self.assertEqual(unambiguous([x, hit("second", "80004000")]), set())
        self.assertEqual(unambiguous([x, hit("second", "80004000", "80005000")]), set())

    def test_branch_target_starts_own_block(self):
        body = code(0x10800003, 0, 0x24420001, 0x24420001, 0x03E00008, 0)
        blocks = analyze(body, 0)["blocks"]
        self.assertEqual(
            [(r["exit"], r["end"]) for r in blocks],
            [("branch", "00000008"), ("fall", "00000010"), ("return", "00000018")],
        )

    def test_spill_candidates(self):
        body = code(0x27BDFFE0, 0xAFA80014, 0x8FA90014, 0x03E00008, 0x27BD0020)
        self.assertEqual(analyze(body, 0)["possible_spills"], [20])

    def test_deque_host_reference(self):
        with tempfile.TemporaryDirectory() as tmp:
            exe = Path(tmp) / "deque"
            subprocess.run(
                [
                    "cc",
                    "-O2",
                    "-Wall",
                    "-Werror",
                    "-Isrc/n64/include", "-I", str(unit_source("deque").parent),
                    "tests/matching/deque_host.c",
                    "-o",
                    exe,
                ],
                check=True,
            )
            subprocess.run([exe], check=True)
