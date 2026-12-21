import unittest
from pathlib import Path

from source_tree import validate


class SourceTreeTest(unittest.TestCase):
    def test_bank_ownership(self):
        manifest = [dict(unit="one", scope="overlay_fire"), dict(unit="both", scope="global"),
                    dict(unit="both", scope="overlay_fire")]
        shared = Path("src/n64/multi_scope/both.c")
        fire = Path("src/n64/overlays/fire/one.c")
        validate(manifest, [shared, fire])
        for other in ([], [fire, fire], [fire.with_name("extra.c"), fire],
                      [Path("src/n64/overlays/earth/one.c")]):
            with self.assertRaises(ValueError):
                validate(manifest, [shared, *other])

    def test_regrouping_is_one_way_and_digest_pinned(self):
        from source_tree import regrouped

        before = dict(scope="overlay_fire", start="802ECE40", status="match", unit="old")
        after = dict(before, unit="joined")
        changes = {("overlay_fire", "802ECE40"): dict(previous="old", unit="joined", sha256="a")}
        self.assertEqual(regrouped(before, after, "a", changes), after)
        for left, right, digest in [
            (after, before, "a"), (before, after, "b"), (before, dict(after, unit="other"), "a"),
            (dict(before, unit="other"), after, "a"), (dict(before, status="nonmatch"), after, "a"),
            (dict(before, scope="overlay_earth"), after, "a"), (dict(before, start="802ECE44"), after, "a"),
        ]:
            with self.assertRaises(ValueError):
                regrouped(left, right, digest, changes)

    def test_tracked_tree(self):
        from layout import rows

        validate(rows("config/functions.tsv"), Path("src").rglob("*.c"))
