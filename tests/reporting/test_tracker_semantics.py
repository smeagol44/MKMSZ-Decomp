"""Semantic reviews must not create matching credit or erase bank identity."""
import tempfile
from pathlib import Path
import unittest

from layout import rows
import semantics as sem
import tracker_data


class SemanticsTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.path = Path(tmp.name) / "ledger.tsv"

    def test_scoped_review_and_limits(self):
        keys = {("overlay_fire", "802ECE30"), ("overlay_earth", "802ECE30")}
        header = sem.REVIEW.replace(" ", "\t") + "\n"
        row = "overlay_fire\t802ECE30\tpartial\tStage\tdocs/tracker.md\tReads state\tOwner unknown\n"
        self.path.write_text(header + row)
        self.assertEqual(list(sem.reviews([self.path], keys)), [("overlay_fire", "802ECE30")])
        for bad in (row + row, row.replace("partial", "probable"), row.replace("fire", "wind"),
                    row.replace("Owner unknown", "-"), row.replace("docs/", "../docs/")):
            self.path.write_text(header + bad)
            with self.assertRaises(ValueError):
                sem.reviews([self.path], keys)

    def test_naming_and_confidence_are_independent(self):
        for name in ("func_80001234", "overlay_wind_func_802ECE30", "bridge_802ED554"):
            self.assertTrue(sem.address_name(name))
        self.assertFalse(sem.address_name("actor_enable_blending"))
        result = sem.summarize([(4, dict(level="unclassified", naming="descriptive")),
                                (64, dict(level="established", naming="address"))])
        self.assertEqual((result["descriptive"], result["address"], result["established_bytes"]), (1, 1, 64))

    def test_partitions_and_reviewed_tiles(self):
        s = tracker_data.snapshot()
        d = s["semantics"]
        total = d["total"]
        self.assertEqual((total["count"], total["size"]), (s["coverage"]["count"], s["coverage"]["size"]))
        for group in ("scopes", "subsystems"):
            for key, value in total.items():
                self.assertEqual(sum(row[key] for row in d[group]), value)
        for scope in s["scopes"]:
            for tile in scope["tiles"]:
                self.assertEqual("semantic" in tile, tile["status"] == "match")
                if "semantic" in tile:
                    x = tile["semantic"]
                    self.assertEqual(bool(x["evidence"]), x["level"] != "unclassified")
        last = d["history"][-1].copy()
        last.pop("name")
        self.assertEqual(last, total)

    def test_history_rejects_stale_or_repeated_inputs(self):
        self.path.write_text(sem.HISTORY.read_text())
        d, _, fingerprint = sem.measure(rows("config/functions.tsv"))
        for key, label in (("b"*64, None), (fingerprint, "Again"), ("c"*64, "IX intake")):
            with self.assertRaises(ValueError):
                sem.history(d["total"], key, record=label, path=self.path)

    def test_identical_labels_in_two_banks(self):
        header = "scope\tstart\tprevious\tname\tsha256\n"
        row = "overlay_fire\t802ECE30\tfunc_802ECE30\tfire_init\t" + "0"*64 + "\n"
        self.path.write_text(header + row + row.replace("fire", "earth"))
        self.assertEqual(len(sem.migrations(self.path)), 2)
        self.path.write_text(header + row + row.replace("overlay_fire", "overlay_earth"))
        with self.assertRaises(ValueError):
            sem.migrations(self.path)

    def test_bad_rename_bank_or_digest(self):
        header = "scope\tstart\tprevious\tname\tsha256\n"
        line = "overlay_fire\t802ECE30\tfire_802ECE30\tfire_init\t" + "0"*64 + "\n"
        for bad in (line+line, line.replace("fire_802", "earth_802"), line[:-3]+"\n",
                    line.replace("fire_init", "func_802ECE30")):
            self.path.write_text(header + bad)
            with self.assertRaises(ValueError):
                sem.migrations(self.path)
