import unittest
from pathlib import Path
from tune import frame_size, template_source

from batch import bucket, expand, symbolize
from checkpoint import chain, normalize
from census import clone_entry, slot_copy, walk
from contexts import build_contexts
from layout import rows, BASE
from native import records, ido_unit
from triage import best
from batch import PROFILES


class EngineTests(unittest.TestCase):
    def test_checkpoints(self):
        raw = bytes(range(4)) * (1 << 20)
        self.assertEqual(normalize(raw, "word-reversed")[:4], bytes(reversed(range(4))))
        a = 0x800EED80
        self.assertEqual(chain({a: a + 0x720, a + 0x720: 0}.get, a), [a, a + 0x720])
        for bad in (a, a + 0x720 * 65, a + 4):
            with self.assertRaises(ValueError):
                chain({a: bad}.get, a)

    def test_context_ranges(self):
        parts = build_contexts()
        self.assertEqual(len(parts), 14)
        self.assertEqual(sum(n for n, path in parts.values()), 1368)

    def test_delay_slot_copy(self):
        code = {
            0: 0x14400004,
            4: 0x8FA40020,
            8: 0x10000006,
            12: 0,
            16: 0x8FA40020,
            20: 0,
        }
        owners = {i: {0} for i in code if i != 16}
        self.assertEqual(slot_copy(code, 16, owners), 0)
        code[8] = 0x14400006
        self.assertIsNone(slot_copy(code, 16, owners))
        code[8] = 0x10000006
        owners[16] = {16}
        self.assertIsNone(slot_copy(code, 16, owners))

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

    def test_symbolize(self):
        code = "x = *(s32 *)0x802E0000 + *(s32 *)0x802E0000 + 0x80001000;"
        body, links = symbolize(code)
        self.assertIn(" + 0x80001000;", body)
        self.assertEqual(links, "addr_802E0000 = 0x802E0000;\n")
        self.assertEqual(body.count("addr_802E0000"), 3)
        mmio = "return *(u32 *)0xA4500004;"
        self.assertEqual(symbolize(mmio), (mmio, ""))

    def test_triage_ties(self):
        row = dict.fromkeys(PROFILES, "-")
        self.assertEqual(best(row), (None, []))
        row.update(gcc2="0", gcc3="0", ido2="3")
        self.assertEqual(best(row), (0, ["gcc2", "gcc3"]))

    def test_ido_rejects_gap(self):
        unit = [r for r in records() if r["unit"] == "wess_system_state"]
        with self.assertRaises(ValueError):
            ido_unit([unit[0], unit[-1]], unit, "-O2")

    def test_manager_search(self):
        self.assertEqual(frame_size(bytes.fromhex("0000000027bdfe10")), 496)
        self.assertIsNone(frame_size(bytes.fromhex("27bd01f0")))
        self.assertEqual(
            template_source(Path("experiments/manager.json")).count("PERM_GENERAL("), 7
        )

    def test_batch(self):
        queue = rows("config/queue_task2.tsv")
        self.assertEqual(len(queue), 879)
        self.assertEqual(len({(r["scope"], r["entry"]) for r in queue}), len(queue))
        self.assertIsNone(expand("M2C_ERROR();"))
        self.assertIn("s16 a", expand("M2C_UNK16 a;"))
        self.assertNotEqual(bucket(64), bucket(68))
