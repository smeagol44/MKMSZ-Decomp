import unittest
from pycparser import c_parser

from source_audit import audit_label_vectors


class LabelAuditTests(unittest.TestCase):
    def test_preserves_ordinary_conjunctions_and_index(self):
        source = """void dispatch(int request, int enabled) {
            static void *actions[] = {
                &&first, &&second, &&first,
            };
            if (enabled && request) goto *actions[request << 1];
        first: return;
        second: return;
        }"""
        view = audit_label_vectors(source)
        self.assertEqual(source.count("\n"), view.count("\n"))
        self.assertIn("enabled && request", view)
        self.assertIn("(void)actions[request << 1]", view)
        self.assertEqual(view.count("& first"), 2)
        c_parser.CParser().parse(view)

    def test_does_not_erase_unrecognized_jumps(self):
        for source in ("goto *other[i];", "static void *a[] = {&&here, guess()}; goto *a[i];",
                       "static void *a[] = {&&here}; goto *other[i];"):
            self.assertIn("goto *", audit_label_vectors(source))
