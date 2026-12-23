"""Functions that must stay on the interpreter although their C is exact. No media."""
import csv
import importlib.util
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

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

    def test_a_hold_does_not_hide_an_indirect_call(self):
        """A caller of a held function that may switch stacks stays interpreted as well."""
        with (self.root / "src/n64/resident/fixture.c").open("a", encoding="utf-8") as f:
            f.write("\nint through(int (*f)(void)) { return f(); }\nint outer(void) { return through(0); }\n")
        table = self.root / "config/functions.tsv"
        lines = [self.row | dict(name=n, start=a, end=b) for n, a, b in
                 (("through", "80000A00", "80000A20"), ("outer", "80000A20", "80000A40"))]
        with table.open("a", encoding="utf-8") as f:
            f.writelines("\t".join(r.values()) + "\n" for r in lines)
        with (self.root / "config/symbols.ld").open("a", encoding="utf-8") as f:
            f.write("through = 0x80000A00;\nouter = 0x80000A20;\n")
        self.hold(name="through", start="80000A00")
        self.assertEqual(lift(self.root, self.out).returncode, 0)
        self.assertEqual(report(self.out)["outer"], "calls through, which may switch stacks")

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

    def test_the_held_functions_are_never_bound(self):
        """The list decides, before anything the lifter can or cannot parse."""
        spec = importlib.util.spec_from_file_location("lift", ROOT / "native/lift/lift.py")
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
        program = module.Program(ROOT)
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
