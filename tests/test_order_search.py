"""order_search: unscorable baselines stop; only EXACT is a match (fake checker)."""

import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from order_search import parse

TOOL = Path(__file__).resolve().parent.parent / "tools" / "order_search.py"
SOURCE = "void f(void)\n{\n    a = 1;\n    b = 2;\n    c = 3;\n}\n"


def run(checker, steps=3):
    with tempfile.TemporaryDirectory() as d:
        d = Path(d)
        (d / "f.c").write_text(SOURCE)
        (d / "wb.py").write_text(checker)
        r = subprocess.run([sys.executable, str(TOOL), "overlay_x", "80000000", "80000010",
                            str(d / "f.c"), "--first", "    a =", "--last", "}",
                            "--steps", str(steps), "--out", str(d / "out"),
                            "--workbench", str(d / "wb.py")], capture_output=True, text=True)
        return r, sorted(p.name for p in (d / "out").rglob("*.c") if p.name != "candidate.c")


class OrderSearch(unittest.TestCase):
    def test_parse(self):
        self.assertEqual(parse("func_1: diff len 8/8 words 2 edits 5\n"), (5, 1))
        self.assertEqual(parse("func_1: EXACT len 8/8 words 0 edits 0\n"), (0, 0))
        # Differing bytes with identical disassembly text are not a match.
        self.assertEqual(parse("func_1: diff len 4/4 words 1 edits 0\n"), (0, 1))
        self.assertLess(parse("f: EXACT len 4/4 words 0 edits 0"), parse("f: diff len 4/4 words 1 edits 0"))
        self.assertIsNone(parse("Traceback (most recent call last):\n"))
        self.assertIsNone(parse(""))

    def test_unscorable_baseline_stops(self):
        r, best = run("import sys\nsys.stderr.write('ROM not found\\n')\nsys.exit(1)\n", steps=50)
        self.assertEqual(r.returncode, 2)
        self.assertIn("ROM not found", r.stderr)
        self.assertIn("baseline could not be scored", r.stderr)
        self.assertEqual(best, [])

    def test_scored_baseline_runs(self):
        r, best = run("print('func_1: diff len 8/8 words 1 edits 4')\n")
        self.assertEqual(r.returncode, 1, r.stderr)
        self.assertIn("start 4", r.stdout)
        self.assertEqual(best, ["best_4.c"])


    def test_zero_edit_diff_is_not_exact(self):
        r, best = run("print('func_1: diff len 4/4 words 1 edits 0')\n")
        self.assertEqual(r.returncode, 1, r.stderr)
        self.assertNotIn("EXACT", r.stdout)
        self.assertEqual(best, ["best_0.c"])

    def test_exact_stops(self):
        r, best = run("print('func_1: EXACT len 4/4 words 0 edits 0')\n", steps=50)
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertEqual(best, ["exact.c"])


if __name__ == "__main__":
    unittest.main()
