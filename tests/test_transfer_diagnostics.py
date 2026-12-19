"""Synthetic linked words only. No build, media or reconstruction inputs."""

import difflib
import struct
import unittest
from unittest.mock import patch

import rabbitizer as rz

from divergence import compare
from trial import disasm


def code(*words):
    return struct.pack(f">{len(words)}I", *words)


class TransferDiagnostics(unittest.TestCase):
    def test_direct_targets_cross_region(self):
        start = 0x8FFFFFFC
        for op in (0x08000000, 0x0C000000):
            with self.subTest(op=op):
                a, b = code(op | 16, 0), code(op | 32, 0)
                delta = list(difflib.unified_diff(disasm(a, start), disasm(b, start)))
                self.assertIn("0x90000040", delta[-3])
                self.assertIn("0x90000080", delta[-2])
                change = compare(a, b, start)["changes"][0]["transfer"]
                self.assertEqual(change["rom"]["target"], "90000040")
                self.assertEqual(change["trial"]["target"], "90000080")
                self.assertFalse(change["slot_changed"])

    def test_indirect_target_and_link_registers(self):
        # jalr ra,t9 -> jalr t9,s0 and jr t9 -> jr s0
        for a, b, links in ((0x0320F809, 0x0200C809, ["ra", "t9"]),
                            (0x03200008, 0x02000008, [None, None])):
            with self.subTest(links=links):
                self.assertNotEqual(disasm(code(a), 0), disasm(code(b), 0))
                diff = compare(code(a, 0), code(b, 0), 0)["changes"][0]
                self.assertEqual(diff["opcode_edits"], 0)  # historical shape metric
                sides = [diff["transfer"][s] for s in ("rom", "trial")]
                self.assertEqual([s["via"] for s in sides], ["t9", "s0"])
                self.assertEqual([s.get("link") for s in sides], links)
                self.assertTrue(all(s["target"] is None for s in sides))

    def test_conditional_link_and_taken_slot(self):
        # bgezal a0,+3 -> bgezall a1,-2
        a, b = code(0x04910003, 0), code(0x04B3FFFE, 0)
        self.assertIn("[delay=taken]", disasm(b, 0x80000100)[0])
        delta = compare(a, b, 0x80000100)["changes"][0]["transfer"]
        self.assertEqual(delta["rom"]["delay"], "always")
        self.assertEqual(delta["trial"]["delay"], "taken")
        self.assertEqual(delta["trial"]["target"], "800000FC")
        self.assertEqual(delta["trial"]["condition_register"], "a1")
        self.assertEqual(delta["trial"]["link"], "ra")

    def test_slot_changes_with_same_opcode_and_truncated_slot(self):
        call = 0x0C000001
        a, b = code(call, 0x24040001), code(call, 0x24040002)
        delta = compare(a, b, 0)["changes"][0]["transfer"]
        self.assertTrue(delta["slot_changed"])
        self.assertEqual(delta["rom"]["slot"], delta["trial"]["slot"])
        delta = compare(code(call), code(call, 0), 0)["changes"][0]["transfer"]
        self.assertTrue(delta["slot_changed"])
        self.assertEqual(delta["rom"]["slot"], "missing")

    def test_branch_alignment_and_decoder_settings(self):
        branch = code(0x45020001, 0)  # bc1fl has no explicit register operand
        before = rz.config.regNames_namedRegisters, rz.config.pseudos_enablePseudos
        self.assertEqual(disasm(branch, 0), disasm(branch, 4))
        self.assertIn("bc1fl .+2 [delay=taken]", disasm(branch, 4)[0])
        with self.assertRaises(struct.error):
            disasm(b"bad", 0)
        self.assertEqual(before, (rz.config.regNames_namedRegisters, rz.config.pseudos_enablePseudos))

    def test_aliases_cannot_hide_word_differences(self):
        with patch("trial.rz.Instruction") as instruction:
            instruction.return_value.disassemble.return_value = "alias"
            a = disasm(code(0x24040001), 0)
            b = disasm(code(0x24040002), 0)
        self.assertNotEqual(a, b)
        self.assertEqual(compare(code(0), code(0), 0)["changes"], [])
