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

    def test_only_pinned_fallbacks_can_change_in_place(self):
        from verify_growth import PROMOTIONS, check_intake, promoted
        for name, (unit, start, end, emitted, diff, old, new) in PROMOTIONS.items():
            size = int(end, 16) - int(start, 16)
            before = dict(scope="global", name=name, start=start, end=end, unit=unit,
                          expected=size, emitted=emitted, first_difference=diff,
                          compiler="gcc", exact=False, status="nonmatch", sha256=old)
            after = promoted(before)
            spec = {k: after[k] for k in ("unit", "name", "status", "compiler", "scope", "start", "end")}
            lines = [new + " global/" + name]
            check_intake([before], [spec], lines)
            self.assertEqual(growth([before], [after]), ({"global": 1}, {"global": size}))
            self.assertEqual(growth([after], [after]), ({}, {}))
            with self.assertRaises(ValueError):
                growth([after], [before])
            with self.assertRaises(ValueError):
                check_intake([before], [spec], [old + " global/" + name])
            for edit in (dict(unit="other"), dict(scope="overlay_fire"), dict(compiler="ido"),
                         dict(sha256="x"), dict(first_difference=8), dict(extra=0)):
                with self.subTest(name=name, edit=edit):
                    with self.assertRaises(ValueError):
                        growth([dict(before, **edit)], [after])
                    with self.assertRaises(ValueError):
                        growth([before], [dict(after, **edit)])
                    with self.assertRaises(ValueError):
                        check_intake([dict(before, **edit)], [spec], lines)
