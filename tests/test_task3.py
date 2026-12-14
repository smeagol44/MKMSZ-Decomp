import unittest

from batch import bucket, expand
from census import clone_entry, walk
from contexts import build_contexts
from layout import rows, BASE
from native import records


class EngineTests(unittest.TestCase):
    def test_context_ranges(self):
        parts = build_contexts()
        self.assertEqual(len(parts), 4)
        self.assertEqual(sum(n for n, path in parts.values()), 344)

    def test_process_entry(self):
        code = {0: 0x3C05802F, 4: 0x24A5FDA8, 8: 0x0C00A0C3, 12: 0x24040015}
        self.assertEqual(clone_entry(code, 8), 0x802EFDA8)
        for pc in code:
            self.assertIsNone(clone_entry(dict(code) | {pc: 0}, 8))

    def test_saved_return_is_scoped(self):
        start = 0x80096344
        code = dict.fromkeys(range(start, 0x80096400, 4), 0)
        code[start] = 0x03E09021
        code[0x800963F8] = 0x02400008
        self.assertEqual(walk(code, start, set(), {})[1][0][1], "saved_return")
        code[start] = 0
        self.assertEqual(walk(code, start, set(), {})[1][0][1], "jr")

    def test_stage_resets(self):
        reset = rows("config/resets.tsv")
        self.assertEqual(
            {r["scope"] for r in reset},
            {r["scope"] for r in rows("config/overlays.tsv")},
        )
        self.assertEqual(sum(int(r["count"]) for r in reset), 96)
        exact = {(r["scope"], r["start"]) for r in records() if r["status"] == "match"}
        for r in reset:
            self.assertIn((r["scope"], r["entry"]), exact)
            self.assertGreaterEqual(int(r["base"], 16), BASE)

    def test_batch(self):
        queue = rows("config/queue_task2.tsv")
        self.assertEqual(len(queue), 879)
        self.assertEqual(len({(r["scope"], r["entry"]) for r in queue}), len(queue))
        self.assertIsNone(expand("M2C_ERROR();"))
        self.assertIn("s16 a", expand("M2C_UNK16 a;"))
        self.assertNotEqual(bucket(64), bucket(68))
