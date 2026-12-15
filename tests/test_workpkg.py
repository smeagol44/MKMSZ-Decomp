import json
import os
import subprocess
import tempfile
import unittest
from pathlib import Path

import workpkg
from layout import SHA, require


class WorkPackageTest(unittest.TestCase):
    """ROM-free checks of the work-package exporter and campaign state."""

    @classmethod
    def setUpClass(cls):
        cls.picks = ["controller_remove", "func_8007CCA0", "bridge_icon_award"]
        cls.image, cls.plan, cls.built = workpkg.blank_image(cls.picks)
        cls.tmp = tempfile.TemporaryDirectory()
        cls.root = Path(cls.tmp.name)
        cls.census = workpkg.fake_census(cls.root / "census", cls.plan)

    @classmethod
    def tearDownClass(cls):
        cls.tmp.cleanup()

    def export(self, plan, keep_going=True):
        return workpkg.build_package(self.image, plan, "test", census=self.census, live_drafts=None,
                                     allow_prior_match=True, keep_going=keep_going)

    def test_round_trip_without_rom(self):
        # Export, verify, compile and score three maintained matches from a blank image.
        workpkg.selftest()

    def test_batch_plan(self):
        plan = workpkg.plan_rows("experiments/workpkg_batch01.tsv")
        primary = [r for r in plan if r["role"] == "primary"]
        self.assertEqual(len(primary), 10)
        self.assertEqual(len({r["family"] for r in primary}), 5)
        # A planned function is either still unmatched or matched by its own work-package unit.
        units = {(r["scope"], r["start"]): r["unit"] for r in workpkg.native.records()}
        for path in sorted(Path("experiments").glob("workpkg_batch*.tsv")):
            for r in workpkg.plan_rows(path):
                unit = units.get((r["scope"], r["entry"]))
                self.assertTrue(unit is None or "_wp_" in unit, (path.name, r["entry"], unit))

    # 1. Spares only replace rejected primaries.
    def test_spares_replace_only_rejected_primaries(self):
        a, ido, bridge = self.plan
        bad = dict(scope="global", entry="80028404", bytes="4", family="G", role="primary")
        bad_spare = dict(scope="global", entry="80028400", bytes="4", family="G", role="spare")
        good_spare = dict(ido, family="G", role="spare")
        unused = dict(bridge, family=a["family"], role="spare")
        plan = [a, bad, unused, bad_spare, good_spare]
        files, manifest = self.export(plan)
        keys = [f["key"] for f in manifest["functions"]]
        self.assertEqual(keys, ["global_80028408", "global_8007CCA0"])
        self.assertEqual(manifest["replacements"], [dict(family="G", rejected="80028404", replacement="8007CCA0")])
        self.assertEqual([r["entry"] for r in manifest["rejected"]], ["80028404", "80028400"])
        self.assertEqual([u["entry"] for u in manifest["unused_spares"]], [bridge["entry"]])
        self.assertFalse([n for n in files if bridge["entry"] in n])
        with self.assertRaises(ValueError):
            self.export([a, bad], keep_going=False)

    # 2. Verification checks every operand and the encoding.
    def test_verify_rejects_operand_change(self):
        files, _ = self.export(self.plan[:1])
        name = "functions/global_80028408/target.s"
        text = files[name].decode()
        changed = text.replace("lui         $v0, 0x802F", "lui         $v1, 0x802F", 1)
        self.assertNotEqual(text, changed)
        words = [int(x, 16) for x in files["functions/global_80028408/target.hex"].decode().split()]
        self.assertEqual(workpkg.assemble(text, 0x80028408, "func_80028408"), words)
        self.assertNotEqual(workpkg.assemble(changed, 0x80028408, "func_80028408"), words)
        files = dict(files)
        files.pop("SHA256SUMS")
        files[name] = changed.encode()
        files["SHA256SUMS"] = "".join(f"{workpkg.digest(files[k])}  {k}\n" for k in sorted(files)).encode()
        archive = self.root / "mkmsz-wp-tampered.tar.gz"
        workpkg.write_archive(files, archive)
        with self.assertRaisesRegex(ValueError, "target.s line"):
            workpkg.verify(archive, self.root / "tampered")
        zipped = self.root / "mkmsz-wp-tampered.zip"
        workpkg.write_zip(files, zipped)
        with self.assertRaisesRegex(ValueError, "target.s line"):
            workpkg.verify(zipped, self.root / "tampered-zip")

    # 4. Ownership, attempts and progress persist as files.
    def test_ownership_and_progress(self):
        files, _ = self.export(self.plan[:1])
        archive = self.root / "mkmsz-wp-own.tar.gz"
        workpkg.write_archive(files, archive)
        package, _ = workpkg.verify(archive, self.root / "own")
        state = self.root / "own-state"
        key = "global_80028408"
        workpkg.claim(state, key, "worker1")
        with self.assertRaisesRegex(ValueError, "owned by worker1"):
            workpkg.claim(state, key, "worker2")
        with self.assertRaisesRegex(ValueError, "owned by worker1"):
            workpkg.attempt(package, key, Path("src/controller.c"), name="controller_remove",
                            state=state, owner="worker2", quiet=True)
        with self.assertRaisesRegex(ValueError, "--owner"):
            workpkg.attempt(package, key, Path("src/controller.c"), name="controller_remove", state=state, quiet=True)
        rec = workpkg.attempt(package, key, Path("src/controller.c"), name="controller_remove",
                              state=state, owner="worker1", quiet=True)
        self.assertTrue(rec["exact"])
        log = (state / key / "attempts.jsonl").read_text().splitlines()
        self.assertEqual(len(log), 1)
        progress = (state / "progress.tsv").read_text().splitlines()
        self.assertIn("\tworker1\tmatched\t1\t0\t", progress[1])
        match = json.loads((state / key / "match.json").read_text())
        self.assertEqual((match["unit"], match["package_sha256"]), ("segment_wp_80028408", files and match["package_sha256"]))
        workpkg.release(state, key, "worker1")
        workpkg.claim(state, key, "worker2")
        events = [json.loads(l)["event"] for l in (state / "events.jsonl").read_text().splitlines()]
        self.assertEqual(events, ["claim", "release", "claim"])

    # 3. Integration uses the newest compatible commit; 5. receipts bind to it.
    def test_integration_and_receipt(self):
        repo = self.root / "repo"
        src = Path(".").resolve()
        subprocess.run(["git", "clone", "-q", "--shared", str(src), str(repo)], check=True)
        head = subprocess.run(["git", "rev-parse", "HEAD"], cwd=src, capture_output=True, text=True).stdout.strip()
        subprocess.run(["git", "checkout", "-q", head], cwd=repo, check=True)
        # A package made at HEAD whose state holds an exact match for a range main still owns.
        files, manifest = self.export(self.plan[:1])
        manifest["repository"]["commit"] = head
        package = self.root / "integ-pkg"
        for name, data in files.items():
            (package / name).parent.mkdir(parents=True, exist_ok=True)
            (package / name).write_bytes(data)
        (package / "manifest.json").write_text(json.dumps(manifest))
        state = self.root / "integ-state"
        workpkg.attempt(package, "global_80028408", Path("src/controller.c"), name="controller_remove",
                        state=state, owner="w", quiet=True)
        with self.assertRaisesRegex(ValueError, "range now maintained"):
            workpkg.integrate(package, state, repo, base=head, run_tests=False, fetch=False)
        # Remove the function on a newer commit: the integration now applies on top of it.
        os.environ.setdefault("GIT_AUTHOR_NAME", "t")
        env = dict(os.environ, GIT_AUTHOR_NAME="t", GIT_AUTHOR_EMAIL="t@t", GIT_COMMITTER_NAME="t",
                   GIT_COMMITTER_EMAIL="t@t")
        tsv = repo / "config/functions.tsv"
        tsv.write_text("".join(l for l in tsv.read_text().splitlines(True) if "\tcontroller_remove\t" not in l))
        sums = repo / "config/matches.sha256"
        sums.write_text("".join(l for l in sums.read_text().splitlines(True) if "/controller_remove\n" not in l))
        subprocess.run(["git", "commit", "-qam", "drop"], cwd=repo, check=True, env=env)
        newer = subprocess.run(["git", "rev-parse", "HEAD"], cwd=repo, capture_output=True, text=True).stdout.strip()
        rec = workpkg.integrate(package, state, repo, base=newer, run_tests=False, fetch=False,
                                out=self.root / "results")
        self.assertEqual(rec["base"], newer)
        self.assertEqual(rec["keys"], ["global_80028408"])
        show = subprocess.run(["git", "show", "--stat", rec["commit"]], cwd=repo, capture_output=True, text=True).stdout
        self.assertIn("src/segment_wp_80028408.c", show)
        self.assertIn("Co-Authored-By", show)
        self.assertTrue(Path(rec["patch"]).is_file())
        check = subprocess.run(["git", "bundle", "list-heads", rec["bundle"]], capture_output=True, text=True)
        self.assertIn(rec["commit"], check.stdout)
        # A package from a commit the base does not contain is refused.
        manifest["repository"]["commit"] = "0" * 40
        (package / "manifest.json").write_text(json.dumps(manifest))
        with self.assertRaisesRegex(ValueError, "does not contain"):
            workpkg.integrate(package, state, repo, base=newer, run_tests=False, fetch=False)
        # Receipts: only for the integrated commit and tree, with both fresh builds equal to the ROM.
        good = dict(kind="mkmsz-workpkg-receipt", commit=rec["commit"], tree=rec["tree"], clean=True,
                    rom_sha256=SHA, outputs={"asm.z64": SHA, "mixed.z64": SHA}, expected=rec["keys"],
                    exact_functions=888, exact_bytes=124428)
        path = self.root / "receipt.json"
        path.write_text(json.dumps(good))
        workpkg.check_receipt(path, state)
        # A census-refresh commit directly on top of the integrated commit is accepted; anything more is not.
        refresh = dict(good, commit="f" * 40, tree="e" * 40, parent=rec["commit"],
                       changed_from_parent=["config/census.json"], census_checked=True)
        path.write_text(json.dumps(refresh))
        workpkg.check_receipt(path, state)
        path.write_text(json.dumps(dict(refresh, changed_from_parent=["config/census.json", "src/x.c"])))
        with self.assertRaisesRegex(ValueError, "more than the census"):
            workpkg.check_receipt(path, state)
        for change in (dict(commit=newer), dict(tree="0" * 40), dict(expected=[]),
                       dict(outputs={"asm.z64": SHA, "mixed.z64": "0" * 64})):
            path.write_text(json.dumps(dict(good, **change)))
            with self.assertRaises(ValueError):
                workpkg.check_receipt(path, state)
        # The SDK build is optional, but when present it must also equal the ROM.
        path.write_text(json.dumps(dict(good, outputs={"asm.z64": SHA, "mixed.z64": SHA, "external.z64": SHA})))
        workpkg.check_receipt(path, state)
        path.write_text(json.dumps(dict(good, outputs={"asm.z64": SHA, "mixed.z64": SHA, "external.z64": "0" * 64})))
        with self.assertRaisesRegex(ValueError, "external.z64"):
            workpkg.check_receipt(path, state)

    def test_receipt_requires_both_builds(self):
        state = self.root / "receipt-state"
        state.mkdir()
        rec = dict(commit="a" * 40, tree="b" * 40, keys=["global_80028408"])
        (state / "integrations.jsonl").write_text(json.dumps(rec) + "\n")
        good = dict(kind="mkmsz-workpkg-receipt", commit=rec["commit"], tree=rec["tree"], clean=True,
                    rom_sha256=SHA, outputs={"asm.z64": SHA, "mixed.z64": SHA}, expected=rec["keys"],
                    exact_functions=1, exact_bytes=4)
        path = self.root / "receipt.json"
        path.write_text(json.dumps(good))
        workpkg.check_receipt(path, state)
        bad = {
            "empty file": {},
            "empty outputs": dict(good, outputs={}),
            "no outputs": {k: v for k, v in good.items() if k != "outputs"},
            "asm only": dict(good, outputs={"asm.z64": SHA}),
            "mixed only": dict(good, outputs={"mixed.z64": SHA}),
            "sdk only": dict(good, outputs={"external.z64": SHA}),
            "unknown build": dict(good, outputs={"asm.z64": SHA, "mixed.z64": SHA, "other.z64": SHA}),
            "outputs list": dict(good, outputs=[SHA, SHA]),
        }
        for name, data in bad.items():
            path.write_text(json.dumps(data))
            with self.subTest(name), self.assertRaises(ValueError):
                workpkg.check_receipt(path, state)
        accepted = [json.loads(l) for l in (state / "receipts.jsonl").read_text().splitlines()]
        self.assertEqual(len(accepted), 1)

    def test_receipt_refuses_wrong_commit_dirty_tree_and_stale_build(self):
        old_read, old_cwd = workpkg.read_rom, os.getcwd()
        repo = self.root / "receipt-repo"
        subprocess.run(["git", "clone", "-q", "--shared", old_cwd, str(repo)], check=True)
        workpkg.read_rom = lambda path: None
        try:
            os.chdir(repo)
            head = subprocess.run(["git", "rev-parse", "HEAD"], capture_output=True, text=True).stdout.strip()
            with self.assertRaisesRegex(ValueError, "receipt requested"):
                workpkg.receipt("rom", "0123456789")
            with self.assertRaisesRegex(ValueError, "not rebuilt"):
                workpkg.receipt("rom", head, make=("true",))
            Path("Makefile").write_text(Path("Makefile").read_text() + "\n")
            with self.assertRaisesRegex(ValueError, "tracked files"):
                workpkg.receipt("rom", head, make=("true",))
        finally:
            os.chdir(old_cwd)
            workpkg.read_rom = old_read

    def test_assignments_and_selection(self):
        explicit = workpkg.exclusions()
        self.assertEqual(explicit["overlay_temple", "802EDF2C"]["owner"], "Astra")
        records = workpkg.native.records()
        nonmatch = [(r["scope"], int(r["start"], 16), int(r["end"], 16)) for r in records if r["status"] != "match"]
        self.assertEqual(workpkg.assigned("global", "8006A594", 64, {}, set(), set(), nonmatch)[0], "Opus")
        self.assertEqual(workpkg.assigned("global", "80001000", 600, {}, set(), set(), [])[0], "Opus")
        self.assertEqual(workpkg.assigned("global", "80001000", 64, {}, {("global", "80001000")}, set(), [])[0],
                         "Astra")
        plan = workpkg.select()
        primary = [p for p in plan if p["role"] == "primary"]
        self.assertTrue(primary)
        self.assertLessEqual(len({p["family"] for p in plan}), 5)
        frozen = workpkg.frozen_exact_drafts()
        covered = [(r["scope"], int(r["start"], 16), int(r["end"], 16)) for r in records]
        for p in plan:
            pc = int(p["entry"], 16)
            self.assertLessEqual(p["bytes"], 256)
            self.assertNotIn((p["scope"], p["entry"]), frozen)
            self.assertNotIn((p["scope"], p["entry"]), explicit)
            self.assertFalse([c for c in covered if c[0] == p["scope"] and c[1] < pc + p["bytes"] and pc < c[2]])


if __name__ == "__main__":
    unittest.main()
