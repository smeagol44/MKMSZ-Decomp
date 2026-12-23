"""Media-free checks for the Sigma V tools and reference tables. The ROM-backed
runs are `temple_run`, `temple_reference`, `temple_functions` and the Temple
stage of ``tools/overlay_host.py``."""
from pathlib import Path
import re
import unittest

from layout import rows
from overlay_host import FIRE, explicit_inputs, script, stage_record, symbols
from source_tree import source
from traces.stages.trace_temple_run import TAPE, decode_tape

DATA = Path("docs/campaigns/sigma/sigma5")


class HostStageTests(unittest.TestCase):
    def test_temple_units_services_and_errors_exist(self):
        stage = stage_record("temple")
        names, _ = symbols(stage.scope)
        units = {r["unit"] for r in rows("config/functions.tsv") if r["scope"] == stage.scope}
        self.assertLessEqual(units - {"awards", "temple_effects"}, set(stage.units))
        self.assertLessEqual({n for n in stage.services}, names.keys())
        for unit, old, new, _ in stage.mutants:
            self.assertIn(unit, stage.units)
            self.assertNotEqual(old, new)
            self.assertEqual(source(unit).read_text().count(old), 1, (unit, old))
        for unit, old, _ in stage.halves:
            self.assertEqual(source(unit).read_text().count(old), 1, (unit, old))

    def test_fire_has_no_half_word_change(self):
        self.assertIs(stage_record("fire"), FIRE)
        self.assertEqual(FIRE.halves, ())

    def test_pointer_bindings_and_memory_barriers_are_removed(self):
        text = explicit_inputs('void f(void) {\n    register Trigger *base __asm__("$2") = a;\n'
                               '    __asm__("" : : "m"(b), "m"(c));\n}\n')
        self.assertIn("Trigger *base = a;", text)
        self.assertNotIn("__asm__", text)

    def test_script_flattens_and_keeps_order_within_a_tick(self):
        self.assertEqual(script([(3, 1, 4, 0), [(0, 2, 4, 1), (3, 3, 4, 2)]], (0, 4, 4, 3)),
                         [(0, 2, 4, 1), (0, 4, 4, 3), (3, 1, 4, 0), (3, 3, 4, 2)])


class ReferenceTableTests(unittest.TestCase):
    def test_tape_covers_the_recorded_run(self):
        events = rows(DATA / "temple-run.tsv")
        self.assertEqual(events[-1]["event"], "stage")
        self.assertGreaterEqual(len(decode_tape(TAPE.read_text())), int(events[-1]["step"]))
        self.assertEqual([e["detail"] for e in events if e["event"] == "retry point"],
                         ["0 to 1", "1 to 2", "2 to 3", "3 to 4", "4 to 5", "5 to 0"])
        self.assertEqual([e["detail"] for e in events if e["event"].startswith("gates")],
                         ["0 to 1", "1 to 3", "3 to 7", "7 to 15"])

    def test_edge_damage_follows_the_source_rule(self):
        self.assertIn("(difficulty + 2) * 4", source("temple_crushing_column").read_text())
        damage = {int(re.search(r"difficulty (\d)", r["scenario"])[1]): int(r["detail"].split()[0])
                  for r in rows(DATA / "temple-reference.tsv") if r["event"] == "edge damage"}
        self.assertEqual(damage, {d: (d + 2) * 4 for d in range(5)})

    def test_observed_functions_match_the_manifest_and_are_reviewed(self):
        manifest = {(r["scope"], r["start"]): r for r in rows("config/functions.tsv")}
        table = rows(DATA / "temple-functions.tsv")
        for r in table:
            row = manifest[r["scope"], r["start"]]
            self.assertEqual(row["name"], r["name"])
            self.assertEqual(int(row["end"], 16) - int(row["start"], 16), int(r["bytes"]))
            self.assertLessEqual(int(r["tape"]), int(r["all"]))
            self.assertIn(r["lab"], ("stock", "replaced"))
        self.assertEqual([r["start"] for r in table if r["review"] == "unclassified"], [])


if __name__ == "__main__":
    unittest.main()
