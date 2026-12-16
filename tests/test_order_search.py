"""order_search: unscorable baselines stop; only EXACT is a match (fake checker)."""

import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from order_search import grouped_stores, join_trials, parse

TOOL = Path(__file__).resolve().parent.parent / "tools" / "order_search.py"
SOURCE = "void f(void)\n{\n    a = 1;\n    b = 2;\n    c = 3;\n}\n"


BRANCH = """void f(void)
{
    if (cond) {
        a.x = 1;
    } else {
        a.x = -1;
    }
"""
STORES = """    a.y = p->y;
    a.z = 0;
    b.y = p->y;
    a.flag = 7;
    dx = 14;
    b.z = 0;
    b.flag = 7;
"""


def run(checker, steps=3, joined=False):
    with tempfile.TemporaryDirectory() as d:
        d = Path(d)
        (d / "f.c").write_text(BRANCH + STORES + "}\n" if joined else SOURCE)
        first = "    a.y =" if joined else "    a ="
        extra = ["--join-prefix", "2"] if joined else []
        (d / "wb.py").write_text(checker)
        r = subprocess.run([sys.executable, str(TOOL), "overlay_x", "80000000", "80000010",
                            str(d / "f.c"), "--first", first, "--last", "}", *extra,
                            "--steps", str(steps), "--out", str(d / "out"),
                            "--workbench", str(d / "wb.py")], capture_output=True, text=True)
        return r, sorted(p.name for p in (d / "out").rglob("*.c") if p.name != "candidate.c")


class OrderSearch(unittest.TestCase):
    def test_join_trials(self):
        pre, window = BRANCH.splitlines(True), STORES.splitlines(True)
        variants = list(join_trials(pre, window, 2))
        self.assertEqual([name for name, _, _ in variants], [
            "original prefix 1", "original prefix 2", "grouped",
            "grouped prefix 1", "grouped prefix 2"])
        _, prefix, tail = variants[-1]
        self.assertEqual("".join(prefix).count("        a.y = p->y;\n        a.z = 0;\n"), 2)
        self.assertEqual(tail, [window[3], window[2], *window[4:]])
        self.assertEqual(grouped_stores(tail), tail)
        self.assertEqual(pre, BRANCH.splitlines(True))
        self.assertEqual(window, STORES.splitlines(True))

    def test_unsupported_join(self):
        pre, window = BRANCH.splitlines(True), STORES.splitlines(True)
        with self.assertRaises(ValueError):
            list(join_trials(pre[:-1], window, 2))
        for stmt in ("return;", "int i = 2;", "a.x = f();", "label: dx = 1;"):
            with self.subTest(stmt=stmt), self.assertRaises(ValueError):
                list(join_trials(pre, window + ["    " + stmt + "\n"], 2))

    def test_join_search_keeps_worse_intermediate(self):
        r, files = run("""import sys
from pathlib import Path
s = Path(sys.argv[5]).read_text()
grouped = s.index('a.flag') < s.index('b.y')
if grouped and s.count('a.z') == 2:
    print('f: EXACT len 4/4 words 0 edits 0')
else:
    print('f: diff len 4/4 words 1 edits', 5 if grouped else 1)
""", joined=True)
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertIn("grouped prefix 2: 0 edits EXACT", r.stdout)
        self.assertEqual(files, ["checkpoint.c", "exact.c"])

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
