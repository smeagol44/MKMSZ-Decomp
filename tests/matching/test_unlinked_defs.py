"""Synthetic big-endian instruction streams only."""

import struct
import unittest

from census import JR_RA
from unlinked_defs import reaching_writes


S0 = 0x24100001  # addiu s0, zero, 1
T0 = 0x24080001
CALL = 0x0C000100  # external jal
JUMP = 0x08000006  # jump to +24
BRANCH = 0x10800003  # beq a0, zero, +16
LIKELY = 0x50800003


def query(words, offset, register="s0", start=0):
    body = struct.pack(f">{len(words)}I", *words)
    return reaching_writes(body, start, start + offset, register)


class ReachingWritesTests(unittest.TestCase):
    def test_two_arms_write_different_values(self):
        # Both arms write. The query precedes the write in the return slot.
        words = [BRANCH, 0, JUMP, S0, S0 + 1, 0, JR_RA, S0]
        self.assertEqual(query(words, 24), dict(status="all-written", writes=[12, 16]))

    def test_bypass_keeps_entry(self):
        words = [BRANCH, 0, S0, 0, JR_RA, 0]
        self.assertEqual(query(words, 16), dict(status="mixed", writes=[8]))
        self.assertEqual(query([BRANCH, 0, 0, 0, JR_RA, S0], 16),
                         dict(status="entry-only", writes=[]))

    def test_annulled_slot_changes_agreement(self):
        words = [BRANCH, S0, 0, 0, JR_RA, 0]
        self.assertEqual(query(words, 16), dict(status="all-written", writes=[4]))
        words[0] = LIKELY
        self.assertEqual(query(words, 16), dict(status="mixed", writes=[4]))

    def test_direct_entry_to_a_jump_slot(self):
        # One path enters +16 directly. The other writes at +8 before
        # executing +16 as its slot. Both reach +24 with the same writer.
        words = [BRANCH, 0, S0, JUMP, S0 + 1, 0, JR_RA, 0]
        self.assertEqual(query(words, 16), dict(status="entry-only", writes=[]))
        self.assertEqual(query(words, 24), dict(status="all-written", writes=[16]))

    def test_indirect_path_blocks_a_result(self):
        words = [BRANCH, S0, 0x01000008, 0, JR_RA, 0]  # jr t0
        self.assertEqual(query(words, 16)["status"], "unknown")

    def test_clobber_is_after_call_slot(self):
        words = [BRANCH, 0, CALL, T0, JR_RA, 0]
        self.assertEqual(query(words, 16)["status"], "entry-only")
        self.assertEqual(query(words, 16, "t0")["status"], "unknown")
        words[3] = S0
        self.assertEqual(query(words, 16), dict(status="mixed", writes=[12]))

    def test_write_after_call_replaces_uncertainty(self):
        words = [CALL, T0, BRANCH, T0, 0, 0, JR_RA, 0]
        self.assertEqual(query(words, 24, "t0"), dict(status="all-written", writes=[12]))

    def test_back_edge_adds_a_source(self):
        base = 0x80000000
        words = [BRANCH, 0, 0x08000000, S0, JR_RA, 0]
        self.assertEqual(query(words, 16, start=base), dict(status="mixed", writes=[base + 12]))

    def test_return_does_not_fall_through(self):
        words = [BRANCH, 0, JR_RA, S0, JR_RA, 0]
        self.assertEqual(query(words, 16), dict(status="entry-only", writes=[]))
        # A detached indirect jump is neither reachable nor a reason to
        # invalidate the closed path.
        words = [JR_RA, 0, 0x01000008, 0]
        self.assertEqual(query(words, 0)["status"], "entry-only")
        self.assertEqual(query(words, 8)["status"], "unknown")

    def test_unsupported_paths_cannot_prove_a_write(self):
        for words in (
            [BRANCH, S0, 0x0085800A, 0, JR_RA, 0],  # conditional movz
            [BRANCH, S0, 0x88100000, 0, JR_RA, 0],  # partial lwl
            [BRANCH, S0, 0x0320F809, 0, JR_RA, 0],  # jalr
            [BRANCH, S0, 0x0C000004, 0, JR_RA, 0],  # in-body jal
            [BRANCH, S0, JUMP, 0, JR_RA, 0],  # jump beyond body
            [BRANCH, S0, 0, 0, S0, JR_RA],  # missing return slot
            [BRANCH, S0, 0, 0, JR_RA, JUMP],  # transfer in slot
            [BRANCH, S0, 0, 0, S0],  # open fallthrough
        ):
            with self.subTest(words=words):
                self.assertEqual(query(words, 16)["status"], "unknown")

    def test_invalid_input_or_query(self):
        for body in (b"", b"abc"):
            self.assertEqual(reaching_writes(body, 0, 0, "s0")["status"], "unknown")
        self.assertEqual(query([JR_RA, 0], 0, "zero")["status"], "unknown")
        self.assertEqual(query([S0, JR_RA, 0], 4)["status"], "unknown")
