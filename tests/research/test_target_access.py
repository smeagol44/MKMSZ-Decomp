import unittest

from target_access import CATALOG, inventory, rows


class TargetAccessTests(unittest.TestCase):
    def setUp(self):
        self.manifest = rows("config/functions.tsv")
        self.catalog = rows(CATALOG)

    def test_current_scope_and_sites(self):
        units, probes = inventory(self.manifest, self.catalog)
        self.assertTrue(units and probes)

    def test_missing_or_changed_review(self):
        with self.assertRaises(ValueError):
            inventory(self.manifest, self.catalog[1:])
        for changes in ({"scope": "other"}, {"delay": "100"}, {"probe": "absent"}):
            with self.subTest(changes=changes), self.assertRaises(ValueError):
                inventory(self.manifest, [dict(self.catalog[0], **changes), *self.catalog[1:]])
