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
