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

    def test_recorded_correction_replaces_an_earlier_name(self):
        from semantics import corrected, migrations
        from verify_growth import renamed
        row = dict(entry("global"), start="800798A8", name="title_menu_run")
        sha = migrations()["global", "800798A8"]["sha256"]
        row["sha256"] = sha
        new = "stage_save_menu_run"
        self.assertEqual(renamed(row, new, migrations(), corrected()), dict(row, name=new))
        for bad in (dict(row, sha256="b"), dict(row, exact=False), dict(row, name="another_name"),
                    dict(row, start="80079A00"), dict(row, scope="overlay_fire")):
            with self.assertRaises(ValueError):
                renamed(bad, new, migrations(), corrected())
        with self.assertRaises(ValueError):
            renamed(dict(row, name=new), "title_menu_run", migrations(), corrected())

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


class RenameTests(unittest.TestCase):
    def test_name_only_transition(self):
        from unittest.mock import patch
        from verify_growth import check_intake
        old = dict(entry("overlay_fire"), name="func_802ECE30", sha256="a"*64, unit="fire", compiler="gcc")
        new = dict(old, name="fire_start")
        change = dict(new, previous=old["name"])
        spec = {k: new[k] for k in ("scope", "start", "end", "unit", "compiler", "name", "status")}
        lines = [new["sha256"] + " overlay_fire/fire_start"]
        with patch("verify_growth.migrations", return_value={("overlay_fire", old["start"]): change}):
            self.assertEqual(growth([old], [new]), ({}, {}))
            self.assertEqual(growth([new], [new]), ({}, {}))
            check_intake([old], [spec], lines)
            for a, b in ((new, old), (old, dict(new, unit="other")), (old, dict(new, compiler="ido")),
                         (old, dict(new, name="fire_stop")), (old, dict(new, sha256="b"*64)),
                         (dict(old, scope="overlay_wind"), dict(new, scope="overlay_wind")),
                         (dict(old, sha256="b"*64), dict(new, sha256="b"*64))):
                with self.assertRaises(ValueError):
                    growth([a], [b])
            with self.assertRaises(ValueError):
                check_intake([old], [dict(spec, name="fire_stop")], lines)
