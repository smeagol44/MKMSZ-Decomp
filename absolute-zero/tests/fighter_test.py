"""No local media is needed. The donor is the Delta VII generated pattern."""
from copy import deepcopy
from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1] / "characters"
sys.path.insert(0, str(ROOT))
import fighter


class Profile(unittest.TestCase):
    def setUp(self):
        self.example = fighter.load(ROOT / "ventus.json")

    def test_resolution(self):
        source = bytes((i*131 + 7) & 255 for i in range(4096))
        resources, _ = fighter.base.resolve(self.example, [source])
        self.assertEqual(resources["gust"], source[2048:2176])
        with self.assertRaises(fighter.Error):
            fighter.base.resolve(self.example, [source[:-1] + b"x"])

    def test_reject(self):
        mutations = [
            lambda p: p["kinds"][0].pop("throw"),
            lambda p: p["kinds"][0].update(kind=1),
            lambda p: p["kinds"][0].update(enemy_move=True),
            lambda p: p["kinds"][0].update(reaction=-1),
            lambda p: p["throws"][0].update(victim_slot=3),
            lambda p: p["specials"][0].update(cleanup="skip"),
            lambda p: p["specials"][0].update(mana_on_entry=1.5),
            lambda p: p["combos"][0].update(to=2),
            lambda p: p["strikes"][0].update(step=1),
            lambda p: p["animations"].pop(),
            lambda p: p["sounds"].append("unknown"),
            lambda p: p.update(callback=123),
            lambda p: p.update(profile="fighter/2"),
        ]
        for i, mutate in enumerate(mutations):
            m = deepcopy(self.example)
            mutate(m["targets"]["native"])
            with self.subTest(i=i), self.assertRaises(fighter.Error):
                fighter.validate(m)
        with self.assertRaises(fighter.Error):
            fighter.unique([("id", 1), ("id", 2)])


if __name__ == "__main__":
    unittest.main()
