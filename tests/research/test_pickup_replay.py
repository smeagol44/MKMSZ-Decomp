"""Original synthetic worlds. No cartridge, ROM extraction or emulation."""

import json
from pathlib import Path
import tempfile
import unittest

from pickup_replay import difference, forecast, key, save


class PickupReplayTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        with tempfile.TemporaryDirectory() as tmp:
            cls.runs = forecast(Path(tmp), "gcc")
        cls.one_space = cls.runs[key("bridge", (0, 1), 9)]

    def test_hidden_contact_and_release(self):
        waits = [e for e in self.one_space if e["event"] == "wait"]
        self.assertEqual(len(waits), 13)
        self.assertEqual((waits[1]["hidden_B"], waits[1]["state"]), (1, 0))
        self.assertEqual((waits[2]["hidden_B"], waits[2]["state"]), (0, 0x30C))
        step3 = [e for e in self.one_space if e["step"] == 3]
        self.assertEqual([e["event"] for e in step3],
                         ["scan", "scan", "texture", "palette", "bridge_icon_award",
                          "insert", "sound", "wait"])
        self.assertEqual((step3[-2]["slot9"], step3[-2]["collected_B"]), (30, 0))
        self.assertEqual((waits[3]["collected_B"], waits[3]["active"], waits[3]["free"]),
                         (1, 1, 2))
        self.assertFalse(any(e["event"] == "scan" and e["a"] == 1
                             for e in self.one_space if e["step"] >= 4))

    def test_full_retries_while_held_and_after_return(self):
        full = self.runs[key("bridge", (0, 1), 10)]
        self.assertEqual([e["step"] for e in full if e["event"] == "full"], [3, 5, 8, 11])
        self.assertTrue(all(e["active"] == 12 and e["free"] == 0 for e in full))
        self.assertFalse(any(e["event"] == "insert" for e in full))

    def test_pair_order_and_free_chain(self):
        for (a, b) in ((0, 1), (2, 0)):
            trace = self.runs[key("bridge", (a, b), 8)]
            self.assertEqual([e["a"] for e in trace if e["event"] == "insert"],
                             [29 + b, 29 + a])
            self.assertEqual((trace[-1]["active"], trace[-1]["free"]), (0, 12))

    def test_receipt_and_first_disagreement(self):
        self.assertEqual(len(self.runs), 54)
        with tempfile.TemporaryDirectory() as tmp:
            path = save(Path(tmp), self.runs)
            self.assertEqual(json.loads(path.read_bytes()), self.runs)
            path.write_bytes(b"{}")
            with self.assertRaisesRegex(ValueError, "receipt"):
                save(Path(tmp), self.runs)
        baseline = self.one_space
        changed = [dict(e) for e in baseline]
        changed[3]["slot9"] = 100
        changed[4]["event"] = "bad"
        self.assertIn("row 3 step 1 slot9", difference(changed, baseline))
        self.assertIn("premature end", difference(baseline[:-1], baseline))
        self.assertIn("missing", difference([{}], baseline))
