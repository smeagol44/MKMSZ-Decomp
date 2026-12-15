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
        # The arms agree on having written, not on the value. The query
        # precedes the write in the return slot.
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

    def test_indirect_path_blocks_a_result(self):
        words = [BRANCH, S0, 0x01000008, 0, JR_RA, 0]  # jr t0
        self.assertEqual(query(words, 16)["status"], "unknown")

    def test_clobber_is_after_call_slot(self):
        words = [BRANCH, 0, CALL, T0, JR_RA, 0]
        self.assertEqual(query(words, 16)["status"], "entry-only")
        self.assertEqual(query(words, 16, "t0")["status"], "unknown")
        words[3] = S0
        self.assertEqual(query(words, 16), dict(status="mixed", writes=[12]))
