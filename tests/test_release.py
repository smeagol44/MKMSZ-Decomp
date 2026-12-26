"""ROM-free regression tests for release identity, selection and assembly."""
import importlib.util
import json
import os
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch
import zipfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "absolute-zero/package"))
import version
import release

REV = "1" * 40


class VersionTests(unittest.TestCase):
    def test_semver_and_next(self):
        self.assertEqual(version.numeric("v0.7.0"), (0, 7, 0))
        for bad in ("0.07.0", "v1.2", "v1.2.3-rc", "v1.2.3+abc", "v1.2.3\n", "v1.2.3;ls"):
            with self.assertRaises(ValueError, msg=bad):
                version.numeric(bad)
        self.assertEqual(version.next_version((0, 7, 0), []), (0, 7, 0))
        self.assertEqual(version.next_version((0, 7, 0), [(0, 7, 0), (0, 7, 9)]), (0, 7, 10))
        self.assertEqual(version.next_version((0, 7, 0), [(0, 6, 9)]), (0, 7, 0))

    def test_plan_refuses_reuse(self):
        with patch.object(version, "tags", return_value=[(0, 7, 0)]):
            self.assertEqual(version.plan(), "0.7.1")
            self.assertEqual(version.plan("v0.8.0"), "0.8.0")
            with self.assertRaises(ValueError):
                version.plan("v0.7.0")

    def test_partial_publication_stops_version_allocation(self):
        # Simulate failure immediately after tag creation, then after draft upload.
        with patch.object(version, "tags", return_value=[(0, 7, 0)]):
            for state in ("", "draft:v0.7.0\n"):
                for request in ("", "v0.7.0", "v0.8.0"):
                    with self.assertRaisesRegex(ValueError, "Incomplete release state"):
                        version.plan(request, state)
            self.assertEqual(version.plan("", "published:v0.7.0\n"), "0.7.1")
        # A published release whose tag disappeared also requires intervention.
        with patch.object(version, "tags", return_value=[]):
            with self.assertRaisesRegex(ValueError, "Incomplete release state"):
                version.plan("", "published:v0.7.0\n")
            self.assertEqual(version.plan("", ""), "0.7.0")

    def fake_git(self, *args):
        return REV if args == ("rev-parse", "HEAD") else str(ROOT) if args == ("rev-parse", "--show-toplevel") else ""

    def test_kinds(self):
        with patch.object(version, "git", side_effect=self.fake_git), patch.dict(os.environ, {}, clear=True):
            self.assertEqual(version.identity()["version"], "v0.7.0-dev+g111111111111")
            with patch.dict(os.environ, {"GITHUB_EVENT_NAME": "pull_request", "GITHUB_REF": "refs/pull/209/merge"}):
                self.assertEqual(version.identity()["version"], "v0.7.0-pr.209+g111111111111")
            with patch.dict(os.environ, {"AZ_RELEASE_VERSION": "0.8.0", "AZ_BUILD_KIND": "dry-run", "AZ_SOURCE_REVISION": REV}):
                self.assertEqual(version.identity()["version"], "v0.8.0-dryrun+g111111111111")
            with patch.dict(os.environ, {"AZ_RELEASE_VERSION": "0.8.0", "AZ_BUILD_KIND": "release", "AZ_SOURCE_REVISION": REV}):
                self.assertEqual(version.identity()["version"], "v0.8.0")
            with patch.dict(os.environ, {"AZ_RELEASE_VERSION": "0.8.0", "AZ_BUILD_KIND": "release", "AZ_SOURCE_REVISION": "2"*40}):
                with self.assertRaises(ValueError):
                    version.identity()

    def test_dirty_and_archive(self):
        def dirty(*args):
            return " M changed" if args[:1] == ("status",) else self.fake_git(*args)
        with patch.object(version, "git", side_effect=dirty), patch.dict(os.environ, {}, clear=True):
            self.assertTrue(version.identity()["version"].endswith(".dirty"))
            with patch.dict(os.environ, {"AZ_RELEASE_VERSION": "0.7.0", "AZ_BUILD_KIND": "release", "AZ_SOURCE_REVISION": REV}):
                with self.assertRaises(ValueError):
                    version.identity()
        with patch.object(version, "git", return_value=""), patch.dict(os.environ, {}, clear=True):
            self.assertEqual(version.identity()["revision"], "unknown")
            self.assertEqual(version.identity()["kind"], "development")
        with patch.object(version, "git", side_effect=self.fake_git), patch.object(version, "tags", return_value=[(0, 7, 0)]), patch.dict(os.environ, {}, clear=True):
            self.assertEqual(version.identity()["kind"], "tagged")
            self.assertIn("-tagged+", version.identity()["version"])

    def test_header_unchanged(self):
        with tempfile.TemporaryDirectory() as folder, patch.object(version, "git", side_effect=self.fake_git), patch.dict(os.environ, {}, clear=True):
            header = Path(folder) / "az_version.h"
            version.write_header(header, version.identity())
            before = header.stat().st_mtime_ns
            version.write_header(header, version.identity())
            self.assertEqual(header.stat().st_mtime_ns, before)
            self.assertIn(REV, header.read_text())


class ReleaseTests(unittest.TestCase):
    def test_real_world_and_tampering(self):
        import subprocess
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            ap = ROOT / "absolute-zero/archipelago"
            subprocess.run([sys.executable, str(ap / "pack.py"), str(root / "mkmsz.apworld")], check=True)
            for p in (ap / "examples").glob("*.yaml"):
                (root / p.name).write_bytes(p.read_bytes())
            self.assertEqual(len(release.world(root)), 3)
            (root / "not-for-distribution.z64").write_bytes(b"fixture")
            with self.assertRaises(ValueError):
                release.world(root)
            (root / "not-for-distribution.z64").unlink()
            with zipfile.ZipFile(root / "mkmsz.apworld", "a") as z:
                z.writestr("private.bin", b"fixture")
            with self.assertRaises(ValueError):
                release.world(root)

    def test_refuses_mismatched_revision(self):
        with tempfile.TemporaryDirectory() as folder, patch.object(release, "git", return_value="2"*40):
            with self.assertRaises(ValueError):
                release.assemble(Path(folder), Path(folder) / "out", "0.7.0", REV, "dry-run")

    def test_candidate_notes(self):
        with patch.object(release, "tags", return_value=[]), patch.object(release, "git", return_value="Test change"):
            notes = release.notes("0.7.0", REV, "dry-run")
            self.assertIn("not an official release", notes)
            self.assertIn(REV, notes)
            self.assertIn("no game media", notes)
            self.assertNotIn("DRY RUN", release.notes("0.7.0", REV, "release"))

    def test_custom_summary_hides_subjects(self):
        changes = "Secret mode Alpha (#220)\nSecret mode Beta (#221)\nAnother title (#220)\nInternal surprise without a PR"
        with patch.object(release, "tags", return_value=[(0, 7, 2)]), patch.object(release, "git", return_value=changes):
            for kind in ("release", "dry-run"):
                notes = release.notes("0.8.0", REV, kind, "New special modes await discovery.")
                self.assertIn("New special modes await discovery.", notes)
                for phrase in ("Secret mode", "Another title", "Internal surprise"):
                    self.assertNotIn(phrase, notes)
                self.assertEqual(notes.count("[#220]("), 1)
                self.assertIn("[#221](https://github.com/smeagol44/MKMSZ-Decomp/pull/221)", notes)
                self.assertIn(REV, notes)
                self.assertIn("no game media", notes)
                self.assertEqual("DRY RUN" in notes, kind == "dry-run")
            self.assertIn("Secret mode Alpha", release.notes("0.8.0", REV, "release"))

    def test_reject_whitespace_summary(self):
        with tempfile.TemporaryDirectory() as folder:
            with self.assertRaisesRegex(ValueError, "whitespace only"):
                release.assemble(Path(folder), Path(folder) / "out", "0.8.0", REV, "release", "  ")

    def test_reject_unexpected_artifact(self):
        with tempfile.TemporaryDirectory() as folder:
            p = Path(folder)
            (p / "expected").write_text("yes")
            release.expect(p, {"expected"})
            (p / "extra").write_text("no")
            with self.assertRaises(ValueError):
                release.expect(p, {"expected"})


if __name__ == "__main__":
    unittest.main()
