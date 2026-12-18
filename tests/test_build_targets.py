"""Target isolation and refusal checks, without game inputs or Git history."""
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


class TargetTests(unittest.TestCase):
    def plan(self, *goals):
        return subprocess.check_output(
            ["make", "--no-print-directory", "-n", *goals], text=True)

    def test_default_stays_n64(self):
        self.assertEqual(self.plan(), self.plan("n64"))
        plan = self.plan("n64-check")
        self.assertNotIn("ps1/", plan)
        self.assertLess(plan.index("cp build/functions-O2.json"), plan.index(" external "))
        self.assertLess(plan.index(" external "), plan.index("cmp build/n64-mixed-report.json"))

    def test_ps1_has_no_n64_prerequisite(self):
        plan = self.plan("ps1", "PS1=private disc.zip")
        self.assertIn('ps1/baseline.py --exe-only "private disc.zip"', plan)
        self.assertIn("cmp ps1/panel.tsv build/ps1/panel-task1.tsv", self.plan("ps1-panel"))
        self.assertNotIn("tools/build.py", plan)
        self.assertNotIn("baserom.z64", plan)
        self.assertIn('analyze "bridge"', self.plan("ps1-analyze", "PS1_SCOPE=bridge"))

    def test_pc_cannot_report_a_build(self):
        p = subprocess.run(["make", "pc"], text=True, capture_output=True)
        self.assertNotEqual(p.returncode, 0)
        self.assertIn("reserved", p.stderr)

    def test_replay_refuses_wrong_manifest_before_media_access(self):
        with tempfile.TemporaryDirectory() as tmp:
            bad = Path(tmp) / "old.tsv"
            bad.write_text("scope\tstart\n")
            p = subprocess.run([sys.executable, "ps1/panel.py", "missing", "unused",
                                "unused", "--task1-manifest", bad], capture_output=True, text=True)
            self.assertNotEqual(p.returncode, 0)
            self.assertIn("wrong Task 1 ranking manifest", p.stderr)
