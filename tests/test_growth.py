import unittest

from verify_growth import check_digests, growth


def entry(scope):
    return dict(scope=scope, name="entry", status="match", exact=True,
                start="802ECE30", end="802ECE40", expected=16, emitted=16, sha256="a")


class GrowthTests(unittest.TestCase):
    def test_distinct_banks(self):
        old = [entry("overlay_fire")]
        counts, sizes = growth(old, old + [entry("overlay_earth")])
        self.assertEqual(counts, {"overlay_earth": 1})
        self.assertEqual(sizes, {"overlay_earth": 16})

    def test_previous_report_is_immutable(self):
        old = [entry("global")]
        with self.assertRaises(ValueError):
            growth(old, [dict(old[0], sha256="b")])

    def test_no_partial_or_nonmatching_credit(self):
        old = [entry("overlay_fire")]
        for change in (dict(emitted=12), dict(exact=False), dict(status="nonmatch")):
            with self.assertRaises(ValueError):
                growth(old, old + [dict(entry("overlay_earth"), **change)])

    def test_reject_duplicate_or_misplaced_digest(self):
        row = entry("overlay_fire")
        line = "a overlay_fire/entry"
        check_digests([line], [row])
        for lines in ([line, line], ["a overlay_earth/entry"], ["b overlay_fire/entry"]):
            with self.assertRaises(ValueError):
                check_digests(lines, [row])
