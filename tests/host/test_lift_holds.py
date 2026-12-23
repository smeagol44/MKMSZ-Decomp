"""Functions that must stay on the interpreter although their C is exact. No media."""
import csv
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
FIXTURE = ROOT / "native/tests/lift_fixture"


def lift(root, out):
    return subprocess.run([sys.executable, ROOT / "native/lift/lift.py", root, out, "--report", out / "report.tsv"],
                          capture_output=True, text=True)


def report(path):
    with (path / "report.tsv").open(encoding="utf-8") as f:
        return {r["name"]: r["result"] for r in csv.DictReader(f, delimiter="\t")}


class LiftHoldTests(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root, self.out = Path(folder.name, "root"), Path(folder.name, "out")
        shutil.copytree(FIXTURE, self.root)
        with (self.root / "config/functions.tsv").open(encoding="utf-8") as f:
            self.row = next(r for r in csv.DictReader(f, delimiter="\t") if r["name"] == "quotient")

    def hold(self, **changes):
        r = self.row | dict(reason="open question") | changes
        columns = "scope", "start", "name", "reason"
        lines = "\t".join(columns), "\t".join(r[c] for c in columns)
        (self.root / "config/lift_holds.tsv").write_text("\n".join(lines) + "\n", encoding="utf-8")

    def test_a_hold_keeps_one_function_interpreted(self):
        self.assertEqual(lift(self.root, self.out).returncode, 0)
        before = report(self.out)
        self.assertEqual(before["quotient"], "lifted")
        self.hold()
        self.assertEqual(lift(self.root, self.out).returncode, 0)
        self.assertEqual(report(self.out), before | {"quotient": "held: open question"})
        self.assertFalse("quotient" in (self.out / "lifted.c").read_text(), "a held function was emitted")

    def test_a_stale_hold_stops_the_build(self):
        for change in (dict(name="renamed"), dict(start="80000000"), dict(reason="")):
            self.hold(**change)
            self.assertNotEqual(lift(self.root, self.out).returncode, 0, change)

    def test_a_64_bit_divisor_stays_with_the_original_routine(self):
        source = self.root / "src/n64/resident/fixture.c"
        text = source.read_text()
        self.assertIn("return a / b;", text)
        for division, result in (("a / (long long)b", "64-bit divisor"), ("(long long)a / b", "lifted")):
            source.write_text(text.replace("return a / b;", f"return (int)({division});"))
            self.assertEqual(lift(self.root, self.out).returncode, 0)
            self.assertIn(result, report(self.out)["quotient"])

    def test_the_two_unsettled_sound_routines_are_held(self):
        with (ROOT / "config/lift_holds.tsv").open(encoding="utf-8") as f:
            held = {(r["scope"], r["start"]) for r in csv.DictReader(f, delimiter="\t")}
        self.assertLessEqual({("global", "80083694"), ("global", "80084C44")}, held)


if __name__ == "__main__":
    unittest.main()
