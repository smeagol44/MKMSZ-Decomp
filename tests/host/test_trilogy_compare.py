"""The comparison with the Trilogy has to notice moves that work but are wrong (SOUL IV).

All takes here are made up; none of the games' data is needed. tools/trilogy/control.py does the
same with the real moves where the user's own images are at hand."""

import copy
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools/trilogy"))

import compare  # noqa: E402

STANCE, MOVE, REACTS = 0x303, 0x603, 0x503
SOUNDS = {7: [("7",)], "throw": [("7",)], 8: [("8",)], "other": [("8",)]}


def take(step, start=6, speed=10.0, damage=12, sound=7, push=4.0, left=0, stops=24, foe=90.0):
    """A thrown projectile, told every `step` steps: 1 as Absolute Zero does, 0.5 as the Trilogy."""

    rows, health, hit = [], 100, None
    for i in range(int(60 / step)):
        t = i * step
        own = step == 1
        row = {"t": t, "x": 0.0, "y": 0.0, "step": (0, 0), "act": MOVE if t < stops else STANCE, "pic": f"throw-{min(int(t // 4), 5)}" if t < stops else "stance-1",
               "left": left, "shots": [], "events": []}
        if t == 2:
            row["events"].append(("sound", sound))
        place = 20 + (t - start) * speed
        if t >= start and hit is None and abs(place) < 200:
            row["shots"].append((place, -60.0, "ball-1", "shot" if own else 0x700, left))
            row["events"].append(("its strike", (30, 60, 28, 10) if own else (23, 60, 20, 10), 0, damage, 5))
            if foe - 15 <= place <= foe + 15:
                hit = t
                health -= damage
        if hit is not None and 0 < t - hit < 12:
            foe += push * step
        row["foe"] = (foe, 0.0, REACTS if hit is not None and t - hit < 12 else STANCE, health, 1)
        rows.append(row)
    return rows


def works(rows):
    """What the older tests asked for: the move starts, ends, and hurts where it should."""

    return rows[0]["act"] == MOVE and rows[-1]["act"] == STANCE and rows[-1]["foe"][3] < 100


class Compare(unittest.TestCase):
    def faults(self, ours, case="hit"):
        return compare.faults(compare.measure(take(0.5), ours, sounds=SOUNDS), case, SOUNDS)

    def told(self, theirs, ours):
        return compare.faults(compare.measure(theirs, ours, sounds=SOUNDS), "hit", SOUNDS)

    def test_the_same_move_is_close(self):
        self.assertEqual(self.faults(take(1, sound="throw")), [])

    def test_wrong_moves_that_work_are_rejected(self):
        for what, wrong, said in (
            ("later", {"start": 12, "stops": 30}, "projectile at 12 not 6"),
            ("too long", {"stops": 34}, "length 34 not 24"),
            ("too strong", {"damage": 24}, "damage [24] not [12]"),
            ("the enemy flies the other way", {"push": -4.0}, "enemy off by"),
            ("looks the other way", {"left": 1}, "looks the other way"),
            ("another sound", {"sound": "other"}, "sounds: no 7"),
        ):
            with self.subTest(what):
                ours = take(1, **{"sound": "throw"} | wrong)
                self.assertTrue(works(ours))
                self.assertIn(said, "; ".join(self.faults(ours)))

    def test_a_projectile_with_another_speed_or_direction_is_rejected(self):
        theirs = take(0.5, foe=145.0)
        for speed, close in ((10.0, True), (16.0, False), (-10.0, False)):
            with self.subTest(speed):
                said = compare.faults(compare.measure(theirs, take(1, sound="throw", speed=speed, foe=145.0), sounds=SOUNDS), "far", SOUNDS)
                self.assertEqual(not said, close, said)

    def test_a_move_that_begins_late_after_its_command_is_rejected(self):
        for theirs, ours, close in ((1, 1, True), (1.5, 1, True), (0, 1, True), (1, 3, False), (-1.5, 1, False), (1, None, False), (None, 1, False), (None, None, True)):
            with self.subTest(theirs=theirs, ours=ours):
                a, b = take(0.5), take(1, sound="throw")
                a[0]["onset"], b[0]["onset"] = theirs, ours
                self.assertTrue(works(b))
                said = self.told(a, b)
                self.assertEqual(not said, close, said)
                if not close:
                    self.assertIn("after the command", said[0])

    def test_nothing_is_not_close(self):
        self.assertEqual(compare.faults(compare.measure(take(0.5), []), "hit"), ["did not begin"])
        self.assertEqual(compare.faults(compare.measure([], take(1)), "hit"), ["not recorded"])

    def test_measuring_keeps_its_input_and_can_run_side_by_side(self):
        theirs, ours = take(0.5), [take(1, sound="throw", start=6 + n % 5, speed=8.0 + n % 7) for n in range(64)]
        before = copy.deepcopy((theirs, ours))
        measure = lambda rows: compare.measure(theirs, rows, sounds=SOUNDS)
        alone = [measure(rows) for rows in ours]
        with ThreadPoolExecutor(8) as pool:
            self.assertEqual(list(pool.map(measure, ours)), alone)
        self.assertEqual((theirs, ours), before)


if __name__ == "__main__":
    unittest.main()
