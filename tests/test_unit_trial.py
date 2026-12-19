"""Whole-unit preflight with invented C and local fixture bytes."""

import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import native
from layout import Region, digest
from trial import compare_report, compile_selected, selected, trial


def row(name, address=0x80001450):
    return dict(unit="lamps", compiler="gcc", scope="global", name=name, status="match",
                start=f"{address:08X}", end=f"{address + 8:08X}")


class UnitTrialTests(unittest.TestCase):
    def test_no_empty_selection_or_ambiguous_overrides(self):
        rows = [row("one"), dict(row("two"), unit="peers")]
        self.assertEqual(selected(rows, ["lamps"]), {"one"})
        for units in ([], ["lamps", "typo"]):
            with self.assertRaises(ValueError):
                selected(rows, units)
        with patch("native.records", return_value=rows), self.assertRaises(ValueError):
            compile_selected(b"", ["lamps", "peers"], src="trial.c")

    def test_compiler_isolation_and_missing_peer(self):
        original = native.OUT
        with patch("native.records", return_value=[row("a"), row("b")]):
            with patch("native.compile_all", return_value=[(row("a"), b"")]):
                with self.assertRaisesRegex(ValueError, "incomplete"):
                    compile_selected(b"", ["lamps"])
            with patch("native.compile_all", side_effect=RuntimeError("broken link")):
                with self.assertRaisesRegex(RuntimeError, "broken link"):
                    compile_selected(b"", ["lamps"])
        self.assertEqual(native.OUT, original)

    def test_lost_peer_and_changed_fallback(self):
        a = dict(row("a"), exact=True)
        b = dict(row("b"), status="nonmatch", exact=False, sha256="old")
        compare_report([a, b], [a, b])
        for rows in ([a], [a, dict(b, sha256="new")], [a, dict(b, exact=True)]):
            with self.assertRaises(ValueError):
                compare_report([a, b], rows)

    def test_relocated_data_must_match(self):
        class Data:
            scope, site, size = "global", 0x80001450, 4

            def location(self):
                return "tail", 4

        def compile_fixture(opt, *, vectors, **kwargs):
            vectors.append((Data(), b"lamp"))
            return [(row("lamp"), bytes(8))]

        with patch("native.records", return_value=[row("lamp")]), \
                patch("native.compile_all", side_effect=compile_fixture), \
                patch("trial.layout", return_value=([Region(4, 12, "binary", "tail")], b"")):
            compile_selected(bytes(8) + b"lamp", ["lamps"])
            with self.assertRaisesRegex(ValueError, "relocated data"):
                compile_selected(bytes(8) + b"lump", ["lamps"])

    def test_period_compiler_detects_changed_neighbor(self):
        # Constant returns fit a return instruction and its delay slot.
        rows = [row("lamp_left"), row("lamp_right", 0x80001458)]
        region = Region(0x2050, 0x2060, "cpu", "global")
        with tempfile.TemporaryDirectory() as tmp, patch("native.records", return_value=rows), \
                patch("native.IDO_BSS", {}), patch("trial.layout", return_value=([region], b"")):
            source = Path(tmp, "lamp.c")
            report = Path(tmp, "prior.json")
            source.write_text("int lamp_left(void){return 7;}\nint lamp_right(void){return 9;}\n")
            bodies = compile_selected(bytes(16), ["lamps"], src=source)
            self.assertEqual([len(code) for _, code in bodies], [8, 8])
            rom = bytes(region.start) + b"".join(code for _, code in bodies)
            report.write_text(json.dumps([dict(r, exact=True, first_difference=None,
                                               expected=8, emitted=8, sha256=digest(code))
                                          for r, code in bodies]))
            trial(rom, "lamps", src=source, against=report, quiet=True)
            source.write_text(source.read_text().replace("return 9", "return 11"))
            with self.assertRaisesRegex(ValueError, "lamp_right"):
                trial(rom, "lamps", src=source, against=report, quiet=True)
