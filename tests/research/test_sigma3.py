"""Media-free checks for the Sigma III tools. The ROM-backed comparisons run
through ``tools/overlay_host.py`` and ``tools/sigma3_fire.py`` themselves."""
import struct
import unittest

from argument_order import scan
from constraint_sweep import braces, remove, spans
from overlay_host import MUTANTS, SERVICES, UNITS, explicit_inputs, normalized, symbols
from sigma3_fire import BASE, Fire, table
from source_tree import source


class ArgumentOrderTests(unittest.TestCase):
    names = {"random_uniform", "random_spread", "other_call", "getter"}

    def found(self, text):
        return {k: len(v) for k, v in scan(text, self.names).items()}

    def test_two_draws_in_one_call(self):
        self.assertEqual(self.found("f(random_uniform(4), random_spread(2));"), {"random": 1, "other": 0})
        self.assertEqual(self.found("f(random_uniform(4), 2);"), {"random": 0, "other": 0})

    def test_two_draws_in_one_expression(self):
        self.assertEqual(self.found("x = random_uniform(4) + random_spread(2);")["random"], 1)

    def test_sequence_points_are_not_hazards(self):
        self.assertEqual(self.found("random_uniform(4) && random_spread(2);")["random"], 0)
        self.assertEqual(self.found("a = random_uniform(4); b = random_spread(2);")["random"], 0)

    def test_other_pairs_are_separate(self):
        self.assertEqual(self.found("f(other_call(1), getter());"), {"random": 0, "other": 1})


class ConstraintTests(unittest.TestCase):
    text = ('#define SET(x) do { x = 1; } while (0)\nint f(int a)\n{\n'
            '    register int r __asm__("$16");\n    __asm__ volatile ("" : "=r"(r));\n    return r;\n}\n')

    def test_removal_keeps_the_declaration(self):
        found = spans(self.text)
        self.assertEqual(len(found), 2)
        plain = remove(self.text, found)
        self.assertNotIn("__asm__", plain)
        self.assertIn("int r;", plain)

    def test_braces_only_change_macros(self):
        loop = "    do { a--; } while (0);\n"
        self.assertIn("#define SET(x) { x = 1; }", braces(self.text))
        self.assertEqual(braces(loop), loop)


class HostComparisonTests(unittest.TestCase):
    def test_every_unit_service_and_mutant_exists(self):
        names, code = symbols("overlay_fire")
        for unit in UNITS:
            self.assertTrue(source(unit).exists(), unit)
        self.assertLessEqual(SERVICES.keys(), names.keys())
        for unit, old, new, _ in MUTANTS:
            self.assertIn(unit, UNITS)
            self.assertNotEqual(old, new)
            self.assertEqual(source(unit).read_text().count(old), 1, (unit, old))


    def test_captures_become_inputs_of_the_right_register(self):
        f = 'void {}(void)\n{{\n    register unsigned n __asm__("${}");\n    __asm__("" : "=r"(n));\n    __asm__("" : : "r"(n));\n}}\n'
        text = explicit_inputs(f.format("a", 16) + f.format("b", 17))
        self.assertLess(text.index("n = overlay_host_register(0);"), text.index("n = overlay_host_register(1);"))
        self.assertNotIn("__asm__", text)
        self.assertEqual(explicit_inputs("int a;\n"), "int a;\n")
        with self.assertRaises(ValueError):
            explicit_inputs('void a(void) { __asm__("nop"); }')

    def test_only_writes_between_calls_are_unordered(self):
        self.assertEqual(normalized(["w 2", "w 1", "c 9", "w 4", "w 3"]), ["w 1", "w 2", "c 9", "w 3", "w 4"])
        self.assertNotEqual(normalized(["c 1", "c 2"]), normalized(["c 2", "c 1"]))


class CatalogTests(unittest.TestCase):
    def fire(self, *words):
        f = Fire.__new__(Fire)
        f.data = struct.pack(f">{len(words)}I", *words)
        return f

    def test_lists_end_at_minus_one(self):
        self.assertEqual(self.fire(0x0005_0007, 0xFFFF_0009).list(BASE), [5, 7])

    def test_table(self):
        self.assertEqual(table(("A", "B"), [(1, 2)]), "| A | B |\n|---|---|\n| 1 | 2 |")


if __name__ == "__main__":
    unittest.main()
