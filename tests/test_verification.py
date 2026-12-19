"""Synthetic report, input-protection and receipt checks. No media or toolchain."""

import contextlib
import json
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

import verify_growth as vg
import workpkg


def entry(**changes):
    row = dict(scope="east", name="pulse", status="match", exact=True,
               start="1000", end="1008", expected=8, emitted=8,
               first_difference=None, sha256=vg.digest(b"fixture"))
    return dict(row, **changes)


class ReportTests(unittest.TestCase):
    def test_reject_duplicate_names_overlaps_and_impossible_matches(self):
        prior = [entry()]
        new = entry(name="wave", start="1008", end="1010")
        self.assertEqual(vg.growth(prior, prior + [new])[1], {"east": 8})
        for edit in (dict(name="pulse"), dict(start="1004", end="100C"),
                     dict(start="1009", end="1011"), dict(exact="False"),
                     dict(exact=1), dict(expected=8.0), dict(emitted=4),
                     dict(first_difference=0), dict(linked_start="1010")):
            with self.subTest(edit=edit), self.assertRaises(ValueError):
                vg.growth(prior, prior + [dict(new, **edit)])
        with self.assertRaisesRegex(ValueError, "digest manifest"):
            vg.check_digests([prior[0]["sha256"] + " east/pulse"], prior * 2)

    def test_fallback_reserves_bytes_but_earns_no_credit(self):
        prior = [entry(status="nonmatch", exact=False, emitted=12, first_difference=4)]
        self.assertEqual(vg.growth(prior, prior + [entry(scope="west")])[1], {"west": 8})
        with self.assertRaisesRegex(ValueError, "overlapping"):
            vg.growth(prior, prior + [entry(name="duplicate")])
        with self.assertRaisesRegex(ValueError, "earlier report"):
            vg.growth(prior, [entry()])

    def test_pin_rejects_otherwise_valid_prefix(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "intake.json"
            full = [entry(), entry(scope="west")]
            path.write_text(json.dumps(full))
            with patch.object(vg, "OMEGA6_SHA", vg.digest(path.read_bytes())):
                self.assertEqual(vg.baseline(path, True), full)
                path.write_text(json.dumps(full[:1]))
                self.assertEqual(vg.baseline(path, False), full[:1])
                with self.assertRaisesRegex(ValueError, "intake"):
                    vg.baseline(path, True)

    def test_intake_allows_additions_and_rejects_changed_ownership_or_digest(self):
        prior = [entry()]
        manifest = [dict(scope="east", name="pulse"), dict(scope="west", name="pulse")]
        lines = [prior[0]["sha256"] + " east/pulse", vg.digest(b"other") + " west/pulse"]
        vg.check_intake(prior, manifest, lines)
        with self.assertRaisesRegex(ValueError, "manifest entry changed"):
            vg.check_intake(prior, manifest[::-1], lines)
        with self.assertRaisesRegex(ValueError, "digest manifest"):
            vg.check_intake(prior, manifest, lines[1:])
        with self.assertRaisesRegex(ValueError, "unexpected"):
            vg.check_digests(lines, prior)

    def test_make_preflight_precedes_generation(self):
        args = ["make", "--no-print-directory", "OMEGA6=1", "ROM=unused"]
        plan = subprocess.check_output(args + ["-n", "n64-check", "PREVIOUS=saved.json"], text=True)
        self.assertLess(plan.index("--preflight"), plan.index("census.py"))
        self.assertLess(plan.index("cp build/functions-O2.json"), plan.index("rm build/functions-O2.json"))
        self.assertLess(plan.index("rm build/functions-O2.json"), plan.index(" external "))
        self.assertEqual(plan.count("--omega6"), 2)
        for previous, error in [("", "requires PREVIOUS"), ("build/mixed.json", "outside build/")]:
            result = subprocess.run(args + ["n64-inputs", "PREVIOUS=" + previous],
                                    capture_output=True, text=True)
            self.assertNotEqual(result.returncode, 0)
            self.assertIn(error, result.stderr)


class ReceiptTests(unittest.TestCase):
    def setUp(self):
        stack = contextlib.ExitStack()
        self.addCleanup(stack.close)
        folder = stack.enter_context(tempfile.TemporaryDirectory())
        stack.enter_context(contextlib.chdir(folder))
        self.rom = Path("source")
        self.rom.write_bytes(b"synthetic")
        Path("build").mkdir()
        stack.enter_context(patch.object(workpkg, "read_rom", return_value=b"synthetic"))

    def test_guard_before_unlink_and_receipt_write(self):
        mixed = Path("build/mixed.z64")
        mixed.write_bytes(b"sentinel")
        with self.assertRaisesRegex(ValueError, "outside build/"):
            workpkg.receipt(mixed, "unused")
        self.assertEqual(mixed.read_bytes(), b"sentinel")
        for path in (Path("build/functions-O2.json"), Path("build/n64-mixed-report.json")):
            path.hardlink_to(self.rom)
            with self.assertRaisesRegex(ValueError, "aliases"):
                vg.protect_input(self.rom)
            path.unlink()
        Path("baseline").symlink_to(mixed)
        with self.assertRaisesRegex(ValueError, "outside build/"):
            vg.protect_input("baseline")
        Path("alias").symlink_to(self.rom)
        Path("copy").hardlink_to(self.rom)
        for out in (self.rom, Path("alias"), Path("copy")):
            with self.subTest(out=out), self.assertRaisesRegex(ValueError, "aliases"):
                workpkg.receipt(self.rom, "unused", out=out)
        self.assertEqual(self.rom.read_bytes(), b"synthetic")

    def test_unlisted_outputs_cannot_alias_either_input(self):
        saved = Path("intake.json")
        saved.write_bytes(b"prior")
        nested = Path("build/c")
        nested.mkdir()
        for source in (self.rom, saved):
            for output in (Path("build/regions.tsv"), Path("build/asm.json"), nested / "trial.o"):
                for link in (output.hardlink_to, output.symlink_to):
                    with self.subTest(source=source, output=output, link=link.__name__):
                        link(source.resolve())
                        with self.assertRaisesRegex(ValueError, "aliases"):
                            vg.protect_input(source)
                        output.unlink()
        # Exercise a directory alias and a cycle without writing through either.
        nested.joinpath("cycle").symlink_to(nested.resolve(), target_is_directory=True)
        vg.protect_input(saved)
        nested.joinpath("redirect").symlink_to(Path.cwd(), target_is_directory=True)
        with self.assertRaisesRegex(ValueError, "aliases"):
            workpkg.receipt(self.rom, "unused")
        self.assertEqual((self.rom.read_bytes(), saved.read_bytes()), (b"synthetic", b"prior"))

    def test_receipt_requires_independent_identical_report_and_digest(self):
        Path("config").mkdir()
        for name in ("functions.tsv", "census.json"):
            (Path("config") / name).write_bytes(b"fixture")
        digests = Path("config/matches.sha256")
        digests.write_text(entry()["sha256"] + " east/pulse\n")
        report = Path("build/functions-O2.json")
        fixture = json.dumps([entry()])

        def run(args, **kwargs):
            if args[1] == "verify":
                report.write_text(fixture)
                for name in ("asm.z64", "mixed.z64"):
                    (Path("build") / name).write_bytes(b"synthetic")
            elif args[1] == "verify-sdk":
                if external is not None:
                    report.write_text(external)
                Path("build/external.z64").write_bytes(b"synthetic")
            return subprocess.CompletedProcess(args, 0, "", "")

        with (patch.object(workpkg, "git", return_value="abc1234"),
              patch.object(workpkg, "clean_tree", return_value=True),
              patch.object(workpkg, "SHA", vg.digest(b"synthetic")),
              patch.object(workpkg.time, "time", return_value=0),
              patch.object(workpkg.subprocess, "run", side_effect=run)):
            for external in (None, "[]"):
                with self.assertRaisesRegex(ValueError, "external report"):
                    workpkg.receipt(self.rom, "abc1234", ultra="fixture")
            external = fixture
            receipt = workpkg.receipt(self.rom, "abc1234", ultra="fixture")
            self.assertEqual(receipt["exact_bytes"], 8)
            digests.write_text("bad east/pulse\n")
            with self.assertRaisesRegex(ValueError, "digest manifest"):
                workpkg.receipt(self.rom, "abc1234")
