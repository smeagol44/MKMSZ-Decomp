"""Synthetic, non-game tests for the whole-function comparison gates."""
import unittest
from collections import Counter

import correspondences as c


class CorrespondenceTests(unittest.TestCase):
    def test_features_ignore_register_allocation_and_nops(self):
        # Two synthetic addiu/branch/return sequences with different registers.
        a = c.feature(0x80010000, [0x24080017, 0x1100FFFE, 0, 0x03E00008, 0], "test")
        b = c.feature(0x80020000, [0x24090017, 0x1120FFFE, 0x03E00008, 0], "test")
        self.assertEqual(a.tokens, b.tokens)
        self.assertEqual(a.literals, b.literals)
        self.assertEqual(a.branches, b.branches)
        self.assertEqual(c.dice(a.flow, b.flow), 1)

    def test_absent_evidence_is_not_perfect(self):
        self.assertIsNone(c.dice(Counter(), Counter()))
        self.assertEqual(c.dice(Counter({1: 1}), Counter({2: 1})), 0)

    def test_scope_preserved_for_reused_overlay_addresses(self):
        self.assertEqual(c.scope_ps("overlay_bridge"), "bridge")
        self.assertEqual(c.scope_ps("overlay_fire"), "fire")
        self.assertNotEqual(c.scope_ps("overlay_bridge"), c.scope_ps("overlay_fire"))
        self.assertTrue(c.held("overlay_water", 0x802F24E8))
        self.assertFalse(c.held("overlay_fire", 0x802F24E8))
        self.assertTrue(c.overlaps(4, 12, [(8, 16)]))
        self.assertFalse(c.overlaps(4, 8, [(8, 16)]))

    def test_anchor_contradiction_and_context_gate(self):
        r = dict(shape=.94, margin=.19, literal=.9, field=.35, flow=.96,
                 agree=1, anchor_calls=2, context_calls=2, context_agree=2)
        self.assertEqual(c.tier(r), "exploratory")
        r.update(agree=2)
        self.assertEqual(c.tier(r), "anchor_supported")
        r.update(agree=0, anchor_calls=0)
        self.assertEqual(c.tier(r), "context_supported")
        r.update(context_agree=0)
        self.assertEqual(c.tier(r), "structural")

    def test_distinct_scope_links(self):
        n = c.feature(0x802ECE30, [0x0C0BB38C, 0x0C004000], "test")
        # Encoded jumps above point to 802ECE30 and 80010000.
        p = c.feature(0x80130FF8, [0x0C04C3FE, 0x0C008000], "test")
        mapping = {("overlay_fire", 0x802ECE30): 0x80130FF8,
                   ("global", 0x80010000): 0x80020000}
        self.assertIn("overlay_fire:802ECE30>fire:80130FF8", c.links(n, p, mapping, "overlay_fire"))
        self.assertNotIn("overlay_fire:", c.links(n, p, mapping, "overlay_bridge"))
        self.assertIn("global:80010000>resident:80020000", c.links(n, p, mapping, "overlay_bridge"))


if __name__ == "__main__":
    unittest.main()
