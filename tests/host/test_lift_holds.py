"""Functions that must stay on the interpreter although their C is exact. No media."""
import csv
import importlib.util
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
FIXTURE = ROOT / "byward/tests/lift_fixture"


def lift(root, out):
    return subprocess.run([sys.executable, ROOT / "byward/lift/lift.py", root, root / "rules", out, "--report", out / "report.tsv"],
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
        # The fixture holds a function of its own. Keep that row.
        text = (FIXTURE / "config/lift_holds.tsv").read_text(encoding="utf-8")
        self.assertEqual(text.splitlines()[0], "\t".join(columns))
        (self.root / "config/lift_holds.tsv").write_text(text + "\t".join(r[c] for c in columns) + "\n", encoding="utf-8")

    def lifted(self):
        """The generated C, and per function whether it may switch threads."""
        text = (self.out / "lifted.c").read_text(encoding="utf-8")
        entries = re.findall(r'\{0x[0-9A-F]{8}u, 0x[0-9A-F]{8}u, \w+, \d, (\d), \d, \d, [^,"]+(?:\{[^}]*\})?, e_\w+, "(\w+)"\}', text)
        self.assertGreater(len(entries), 50)
        return text, {name: waits == "1" for waits, name in entries}

    def test_a_hold_keeps_one_function_interpreted(self):
        self.assertEqual(lift(self.root, self.out).returncode, 0)
        before = report(self.out)
        self.assertEqual((before["quotient"], before["held"]), ("lifted", "held: synthetic"))
        text, entries = self.lifted()
        self.assertIn("n_global_quotient(", text)
        self.assertIn("quotient", entries)
        self.hold()
        self.assertEqual(lift(self.root, self.out).returncode, 0)
        self.assertEqual(report(self.out), before | {"quotient": "held: open question"})
        text, entries = self.lifted()
        self.assertNotRegex(text, r"\w_global_quotient\b", "a held function was emitted")
        self.assertNotIn("quotient", entries)

    def test_a_failed_comparison_denies_native_code_unless_its_cause_is_the_layout(self):
        """held.tsv is the working list of the derivation. Only a row that says `layout`
        leaves the function native. Every other kind, a missing one too, keeps it interpreted."""
        table = self.root / "rules/held.tsv"
        for kind, native in (("layout", True), ("result", False), ("unknown", False), ("", False)):
            table.write_text(f"scope\tstart\tkind\treason\nglobal\t{self.row['start']}\t{kind}\tdiffers\n", encoding="utf-8")
            self.assertEqual(lift(self.root, self.out).returncode, 0)
            text, entries = self.lifted()
            self.assertEqual(report(self.out)["quotient"], "lifted" if native else "held: differs")
            self.assertEqual(("quotient" in entries, "n_global_quotient(" in text), (native, native), kind)
        # A trace still lifts it, so that its fault can be found.
        subprocess.run([sys.executable, ROOT / "byward/lift/lift.py", self.root, self.root / "rules", self.out, "--trace", self.out / "points.json"],
                       check=True, capture_output=True)
        self.assertIn("quotient", self.lifted()[1])
        table.write_text("scope\tstart\tkind\treason\nglobal\t80000004\tlayout\tdiffers\n", encoding="utf-8")
        self.assertNotEqual(lift(self.root, self.out).returncode, 0, "a row that names nothing")

    def test_a_native_caller_reaches_a_held_function_through_the_interpreter(self):
        """A call by name has no native body to skip to. byward/tests/lift.c runs this case."""
        self.assertEqual(lift(self.root, self.out).returncode, 0)
        text, entries = self.lifted()
        self.assertIn("asks_held", entries)
        self.assertNotIn("held", entries)
        self.assertNotRegex(text, r"\w_global_held\b")
        self.assertRegex(text, r"lift_call\(s, 0x80000A80u")

    def test_a_hold_does_not_hide_an_indirect_call(self):
        """An unknown target may switch threads. A caller of a held function that makes
        such a call still needs a host stack, and enters it on the interpreter."""
        with (self.root / "src/n64/resident/fixture.c").open("a", encoding="utf-8") as f:
            f.write("\nint through(int (*f)(void)) { return f(); }\nint outer(void) { return through(0); }\n")
        table = self.root / "config/functions.tsv"
        lines = [self.row | dict(name=n, start=a, end=b) for n, a, b in
                 (("through", "80000C00", "80000C20"), ("outer", "80000C20", "80000C40"))]
        with table.open("a", encoding="utf-8") as f:
            f.writelines("\t".join(r.values()) + "\n" for r in lines)
        with (self.root / "config/symbols.ld").open("a", encoding="utf-8") as f:
            f.write("through = 0x80000C00;\nouter = 0x80000C20;\n")
        for held in (False, True):
            if held:
                self.hold(name="through", start="80000C00")
            self.assertEqual(lift(self.root, self.out).returncode, 0)
            text, waits = self.lifted()
            self.assertEqual(report(self.out)["outer"], "lifted")
            self.assertTrue(waits["outer"], held)
            self.assertFalse(waits["quotient"] or waits["asks_held"], "not every function waits")
            self.assertEqual("through" in waits, not held)
            self.assertEqual("n_global_through(" in text, not held)
        self.assertRegex(text, r"lift_call\(s, 0x80000C00u")

    def test_a_layout_may_not_set_a_word_that_native_code_keeps(self):
        """`phase` lives in the original's own place, 24 bytes below the caller. A rule
        for that word would come on top of the native store. Every other word is fine."""
        with (self.root / "config/functions.tsv").open(encoding="utf-8") as f:
            start = next(r["start"] for r in csv.DictReader(f, delimiter="\t") if r["name"] == "from_stack")
        table = self.root / "rules/layouts.tsv"
        text = table.read_text(encoding="utf-8")
        for place, kept in ((16, False), (18, False), (12, True), (20, True)):
            table.write_text(text + f"global\t{start}\t*\t40\t\t\t\ts0 sp+{place}{':2' if place == 18 else ''} #1\t\n", encoding="utf-8")
            result = lift(self.root, self.out)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual("from_stack sets a local" in result.stderr, not kept, place)
            self.assertEqual(f"fp + {place}u, 0x1u" in self.lifted()[0], kept, place)

    def test_a_stale_hold_stops_the_build(self):
        for change in (dict(name="renamed"), dict(start="80000000"), dict(reason="")):
            self.hold(**change)
            self.assertNotEqual(lift(self.root, self.out).returncode, 0, change)

    def test_a_64_bit_division_repeats_the_original_routine(self):
        """The routine and the host's operator disagree for some divisors of 2^32 or
        more. Such a division never becomes a host operator. byward/tests/lift.c and
        lift_compare --assembly check the values."""
        source = self.root / "src/n64/resident/fixture.c"
        text = source.read_text()
        plain = "int quotient(int a, int b)\n{\n    return a / b;"
        self.assertIn(plain, text)
        for division, helper in (("a / (long long)b", "lift_sdiv64"), ("(long long)a / b", "lift_sdiv64"),
                                 ("a % (long long)b", "lift_smod64"), ("a / (unsigned long long)b", "lift_udiv64"),
                                 ("(unsigned long long)a % b", "lift_umod64"), ("a / 0x100000000LL", "lift_sdiv64"),
                                 ("a / b", "lift_sdiv32"), ("a / 3LL", None)):
            source.write_text(text.replace(plain, plain.replace("a / b", f"(int)({division})")))
            self.assertEqual(lift(self.root, self.out).returncode, 0)
            self.assertEqual(report(self.out)["quotient"], "lifted")
            body = self.lifted()[0].split("n_global_quotient(Machine *s, Word fp", 2)[2].split("\n}\n")[0]
            self.assertEqual(re.findall(r"lift_[su](?:div|mod)\d+", body), [helper] if helper else [], division)
            self.assertEqual(bool(re.search(r"\) [/%] ", body)), helper is None, division)

    def test_a_layout_holds_for_one_version_of_a_function(self):
        """Its rules name points of the lowered code. After a change that moves
        them, the function has no layout until derive.py runs again."""
        table = self.root / "rules/layouts.tsv"
        with table.open(encoding="utf-8") as f:
            row = next(csv.DictReader(f, delimiter="\t"))
        trace = self.out / "points.json"
        self.out.mkdir()

        def build(source):
            table.write_text("\t".join(row) + "\n" + "\t".join((row | dict(source=source)).values()) + "\n", encoding="utf-8")
            result = lift(self.root, self.out)
            self.assertEqual(result.returncode, 0, result.stderr)
            exact = re.search(r'\{0x\w+u, 0x\w+u, \w+, \d, \d, \d, (\d), [^"\n]*"stepper"', (self.out / "lifted.c").read_text(encoding="utf-8"))
            return int(exact[1]), "global stepper" in result.stderr

        def version():
            subprocess.run([sys.executable, ROOT / "byward/lift/lift.py", self.root, self.root / "rules", self.out, "--trace", trace],
                           check=True, capture_output=True)
            return next(f["source"] for f in json.loads(trace.read_text()) if f["name"] == "stepper")

        first = version()
        self.assertEqual(build(first), (1, False))
        source = self.root / "src/n64/resident/fixture.c"
        text = source.read_text(encoding="utf-8")
        source.write_text(re.sub(r"\bodd\b", "parity", text), encoding="utf-8")
        self.assertEqual((version(), build(first)), (first, (1, False)), "a new name changes nothing")
        source.write_text(text.replace("odd = step & 1", "odd = step & 3"), encoding="utf-8")
        self.assertNotEqual(version(), first)
        self.assertEqual(build(first), (0, True))

    def test_the_held_functions_are_never_bound(self):
        """The list decides, before anything the lifter can or cannot parse."""
        spec = importlib.util.spec_from_file_location("lift", ROOT / "byward/lift/lift.py")
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
        program = module.Program(ROOT, ROOT / "absolute-zero/lift")
        held = {("global", "80083694"), ("global", "80084C44"), ("global", "8008E880")}
        program.rows = [r for r in program.rows if (r["scope"], r["start"]) in held]
        self.assertEqual(len(program.rows), len(held))
        with patch.object(module, "Lowerer", side_effect=AssertionError("a held function reached the lifter")):
            program.lift_all()
        self.assertEqual((program.lifted, program.order), ({}, []))
        for r in program.rows:
            self.assertTrue(program.rejected[r["scope"], r["name"]].startswith("held: "), r["name"])


if __name__ == "__main__":
    unittest.main()
