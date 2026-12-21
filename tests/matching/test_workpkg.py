import json
import os
import subprocess
import tempfile
import unittest
from contextlib import chdir
from pathlib import Path
from unittest.mock import patch

import workpkg
from layout import SHA, require
from source_tree import regrouped, unit_migrations


class NestedPackageTest(unittest.TestCase):
    def test_read_then_integrate_in_one_checkout(self):
        # Keep the real declaration reader, but use a minimal manifest in
        # place of the production compiler-profile and ROM layout checks.
        with tempfile.TemporaryDirectory() as tmp, chdir(tmp):
            tree = Path(tmp)
            Path("src/n64").mkdir(parents=True)
            Path("config").mkdir()
            manifest = Path("config/functions.tsv")
            manifest.write_text("start\tend\tunit\tname\tstatus\tcompiler\tscope\n")
            Path("config/symbols.ld").touch()
            for scope, unit, owner in [("global", "first", "resident/unclassified"),
                                       ("overlay_fire", "second", "overlays/fire")]:
                start = 0x80001000 if scope == "global" else 0x802ECE40
                meta = dict(start=f"{start:08X}", end=f"{start + 8:08X}", unit=unit, name=unit, scope=scope,
                            profile="gcc2", compiler="gcc", package_sha256="a" * 64)
                package = dict(sha256=meta["package_sha256"], callees=[], data=[])
                self.assertIsNone(workpkg.compatible(tree, workpkg.rows(manifest), meta, package))
                workpkg.add_function(tree, package, meta, f"int {unit}(void) {{ return 0; }}")
                expected = tree / "src/n64" / owner / (unit + ".c")
                self.assertEqual(workpkg.unit_source(unit, tree), expected)
                self.assertFalse(Path("src", unit + ".c").exists())
                self.assertIn("already exists", workpkg.compatible(tree, [], meta, package))
                with patch.object(workpkg.native, "records", return_value=workpkg.rows(manifest)):
                    self.assertEqual(workpkg.declarations()[scope, meta["start"]],
                                     (unit, f"int {unit}(void);"))


class WorkPackageTest(unittest.TestCase):
    """ROM-free checks of the work-package exporter and campaign state."""

    @classmethod
    def setUpClass(cls):
        cls.picks = ["controller_remove", "audio_delay_samples", "bridge_icon_award"]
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
        # Require the original package key or its exact, digest-pinned successor.
        units = {(r["scope"], r["start"]): r for r in workpkg.native.records()}
        moves = unit_migrations()
        hashes = {name: sha for sha, name in
                  (line.split() for line in Path("config/matches.sha256").read_text().splitlines())}
        for path in sorted(Path("experiments").glob("workpkg_batch*.tsv")):
            for r in workpkg.plan_rows(path):
                key = r["scope"], r["entry"]
                if key in units:
                    row = units[key]
                    original = dict(row, unit=workpkg.default_unit(*key))
                    digest = hashes[row["scope"] + "/" + row["name"]]
                    self.assertEqual(regrouped(original, row, digest, moves), row)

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
    def test_export_is_independent_of_build_disassembly(self):
        config = workpkg.rz.config
        for field in ("regNames_namedRegisters", "pseudos_enablePseudos"):
            self.addCleanup(setattr, config, field, getattr(config, field))
            setattr(config, field, False)
        files, _ = self.export(self.plan[:1])
        self.assertIn(b"lui         $v0, 0x802F", files["functions/global_80028408/target.s"])
        self.assertFalse(config.regNames_namedRegisters)
        self.assertFalse(config.pseudos_enablePseudos)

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
            workpkg.attempt(package, key, Path("src/n64/resident/mixed/controller.c"), name="controller_remove",
                            state=state, owner="worker2", quiet=True)
        with self.assertRaisesRegex(ValueError, "--owner"):
            workpkg.attempt(package, key, Path("src/n64/resident/mixed/controller.c"), name="controller_remove", state=state, quiet=True)
        rec = workpkg.attempt(package, key, Path("src/n64/resident/mixed/controller.c"), name="controller_remove",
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
        workpkg.attempt(package, "global_80028408", Path("src/n64/resident/mixed/controller.c"), name="controller_remove",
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
        show = subprocess.run(["git", "show", "--stat=160", rec["commit"]], cwd=repo, capture_output=True, text=True).stdout
        self.assertIn("src/n64/resident/unclassified/segment_wp_80028408.c", show)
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

    # 6. accept-tail: an exact extent plus the dead epilogue that the ROM holds after it.
    TAIL_SOURCE = ("void wp_tail_callee(int);\n\n"
                   "void wp_tail_fixture(int a)\n{\n    for (;;) {\n        wp_tail_callee(a);\n    }\n}\n")

    def tail_fixture(self, label, extent_words=None, rom_patch=None, census_next=None, repo_rows=(),
                     text=None, rom_words=None):
        """A synthetic package whose extent ends at the loop's final jump, a blank ROM image that holds
        the compiled words (and, unless patched, the same epilogue after the extent) and a fake census."""
        pc = 0x80001000
        folder = self.root / ("tail-" + label)
        source = folder / "tail.c"
        source.parent.mkdir(parents=True)
        source.write_text(text or self.TAIL_SOURCE)
        callee = dict(address="80001400", name="wp_tail_callee", declaration=None, declaration_source=None,
                      verified=False)
        info = dict(key="global_80001000", scope="global", start="80001000", label="wp_tail_fixture",
                    callees=[callee], data=[], compiler=dict(name="gcc2"))
        code, error = workpkg.build_trial(info, source, "wp_tail_fixture", "gcc2")
        self.assertIsNone(error)
        words = [w for w, in workpkg.struct.iter_unpack(">I", code)]
        if extent_words is None:  # the extent ends with the final jump and its delay slot
            extent_words = max(i for i, w in enumerate(words) if w >> 26 == 2) + 2
        n = 4 * extent_words
        region = {r.name: r for r in workpkg.layout()[0] if r.role == "cpu"}["global"]
        off = region.start + pc - region.vma
        image = bytearray(workpkg.SIZE)
        image[off:off + len(code)] = code
        if rom_patch is not None:
            image[off + rom_patch:off + rom_patch + 4] = bytes(4)
        for at, word in (rom_words or {}).items():  # ROM offsets relative to the fixture's start
            image[off + at:off + at + 4] = word.to_bytes(4, "big")
        goal = code[:n]
        info.update(end=f"{pc + n:08X}", bytes=n, sha256=workpkg.digest(goal), rom_start=f"{off:06X}",
                    region_vma=f"{region.vma:08X}", family="tail", role="primary")
        package = folder / "package"
        base = package / "functions" / info["key"]
        base.mkdir(parents=True)
        (base / "info.json").write_text(json.dumps(info))
        (base / "target.hex").write_text("".join(f"{w:08X}\n" for w in words[:extent_words]))
        (package / "manifest.json").write_text(json.dumps(dict(batch="tail", functions=[
            dict(key=info["key"], scope="global", start=info["start"], bytes=n, sha256=info["sha256"],
                 family="tail", role="primary")])))
        census = folder / "census"
        census.mkdir()
        nxt = census_next if census_next is not None else pc + len(code)
        (census / "entries.tsv").write_text(
            "scope\tentry\tclass\tname\tevidence\tbytes\tshared_bytes\tranges\topen_edges\n"
            f"global\t80001000\taddress\t\taddress\t{n}\t0\t80001000-{pc + n:08X}\t0\n"
            f"global\t{nxt:08X}\tconfirmed\t\tcall\t16\t0\t{nxt:08X}-{nxt + 16:08X}\t0\n")
        repo = folder / "repo"
        (repo / "config").mkdir(parents=True)
        (repo / "config/functions.tsv").write_text("start\tend\tunit\tname\tstatus\tcompiler\tscope\n"
                                                   + "".join("\t".join(r) + "\n" for r in repo_rows))
        return dict(package=package, state=folder / "state", key=info["key"], source=source, rom=bytes(image),
                    repo=repo, census=census, code=code, n=n, info=info)

    def accept(self, f):
        return workpkg.accept_tail(f["package"], f["state"], f["key"], f["source"], f["rom"], repo=f["repo"],
                                   census=f["census"], name="wp_tail_fixture", owner="w", quiet=True)

    def test_accept_tail(self):
        f = self.tail_fixture("ok")
        k = (len(f["code"]) - f["n"]) // 4
        self.assertGreaterEqual(k, 4)
        # `try` scores the trailing epilogue as edits and never matches.
        plain = workpkg.attempt(f["package"], f["key"], f["source"], name="wp_tail_fixture", quiet=True)
        self.assertEqual((plain["exact"], plain["score"]), (False, k))
        rec = self.accept(f)
        self.assertEqual((rec["accepted"], rec["tail"], rec["end"]), (True, k, f"{0x80001000 + len(f['code']):08X}"))
        self.assertTrue(0x80001000 <= int(rec["loop_target"], 16) < 0x80001000 + f["n"])
        folder = f["state"] / f["key"]
        self.assertEqual((folder / "match.c").read_text(), self.TAIL_SOURCE)
        self.assertFalse((folder / "match.json").exists())
        meta = workpkg.match_meta(folder)
        self.assertEqual((meta["end"], meta["bytes"], meta["extent_bytes"], meta["tail"]),
                         (rec["end"], len(f["code"]), f["n"], k))
        self.assertEqual(meta["match_sha256"], workpkg.digest(f["code"]))
        log = [json.loads(l) for l in (folder / "attempts.jsonl").read_text().splitlines()]
        self.assertEqual((log[-1]["accepted"], log[-1]["tail"]), (True, k))
        self.assertIn("\tmatched\t", (f["state"] / "progress.tsv").read_text())
        # integrate writes the extended end and the extended unit's hash.
        tree = self.root / "tail-ok" / "tree"
        (tree / "src").mkdir(parents=True)
        (tree / "config").mkdir()
        (tree / "config/functions.tsv").write_text("start\tend\tunit\tname\tstatus\tcompiler\tscope\n")
        (tree / "config/matches.sha256").write_text("")
        (tree / "config/symbols.ld").write_text("")
        self.assertIsNone(workpkg.compatible(tree, [], meta, dict(sha256=f["info"]["sha256"])))
        workpkg.add_function(tree, f["info"], meta, (folder / "match.c").read_text())
        row = workpkg.rows(tree / "config/functions.tsv")[0]
        self.assertEqual((row["start"], row["end"], row["unit"]), ("80001000", rec["end"], "segment_wp_80001000"))
        self.assertEqual((tree / "config/matches.sha256").read_text(),
                         f"{workpkg.digest(f['code'])} global/wp_tail_fixture\n")
        self.assertIn("wp_tail_callee = 0x80001400;", (tree / "config/symbols.ld").read_text())

    def test_accept_tail_rejects_tail_unlike_rom(self):
        f = self.tail_fixture("rom", rom_patch=None)
        f = self.tail_fixture("rom-diff", rom_patch=f["n"])  # the ROM's first tail word is a nop
        with self.assertRaisesRegex(ValueError, "differs from the ROM"):
            self.accept(f)
        self.assertFalse((f["state"] / f["key"] / "match.c").exists())

    def test_accept_tail_rejects_fall_through(self):
        # A plain call: cutting the extent after the jal leaves an epilogue that the call returns into.
        text = "void wp_tail_callee(int);\n\nvoid wp_tail_fixture(int a)\n{\n    wp_tail_callee(a);\n}\n"
        f = self.tail_fixture("fall", text=text, extent_words=4)
        with self.assertRaisesRegex(ValueError, "does not end with an unconditional jump back"):
            self.accept(f)
        self.assertFalse((f["state"] / f["key"] / "match.c").exists())

    def test_accept_tail_rejects_alternate_entry(self):
        ok = self.tail_fixture("entry-probe")
        tail_start = 0x80001000 + ok["n"]
        far = len(ok["code"]) + 0x40  # some other code in the same region
        cases = {
            "jump": 0x08000000 | ((tail_start & 0x0FFFFFFF) >> 2),            # j into the tail
            "slot": 0x0C000000 | (((0x80001000 + len(ok["code"]) - 4) & 0x0FFFFFFF) >> 2),  # jal to the jr ra slot
            "pointer": tail_start + 4,                                          # a jump-table word
        }
        for label, word in cases.items():
            f = self.tail_fixture("entry-" + label, rom_words={far: word})
            with self.assertRaisesRegex(ValueError, "are referenced"):
                self.accept(f)
            self.assertFalse((f["state"] / f["key"] / "match.c").exists())
        # A branch elsewhere in the region whose target is the tail counts too.
        b = 0x10000000 | (((tail_start - (0x80001000 + far + 4)) >> 2) & 0xFFFF)  # b tail_start
        f = self.tail_fixture("entry-branch", rom_words={far: b})
        with self.assertRaisesRegex(ValueError, "are referenced"):
            self.accept(f)

    def test_accept_tail_rejects_entry_at_delay_word(self):
        # Entering at the closing jump's delay slot runs that word and falls through into the tail, so
        # a static reference to the delay word blocks the tail like one to the tail itself.
        ok = self.tail_fixture("delay-probe")
        delay = 0x80001000 + ok["n"] - 4
        far = len(ok["code"]) + 0x40
        cases = {
            "jump": 0x08000000 | ((delay & 0x0FFFFFFF) >> 2),                       # j delay word
            "branch": 0x10000000 | (((delay - (0x80001000 + far + 4)) >> 2) & 0xFFFF),  # b delay word
            "pointer": delay,                                                     # a jump-table word
        }
        for label, word in cases.items():
            f = self.tail_fixture("delay-" + label, rom_words={far: word})
            with self.assertRaisesRegex(ValueError, f"delay word and tail {delay:08X}-.* are referenced"):
                self.accept(f)
            self.assertFalse((f["state"] / f["key"] / "match.c").exists())

    def test_closing_jump_must_precede_its_delay_slot(self):
        pc, nop = 0x80001000, 0
        j = lambda target: 0x08000000 | ((target & 0x0FFFFFFF) >> 2)
        body = lambda target: b"".join(w.to_bytes(4, "big") for w in (nop, nop, j(target), nop))
        self.assertEqual(workpkg.closing_jump_target(body(pc), pc), pc)
        self.assertEqual(workpkg.closing_jump_target(body(pc + 4), pc), pc + 4)
        self.assertEqual(workpkg.closing_jump_target(body(pc + 8), pc), pc + 8)  # the jump itself
        for target in (pc + 12, pc + 16, pc - 4):  # its own delay slot, past the extent, before it
            with self.assertRaisesRegex(ValueError, "before its delay slot"):
                workpkg.closing_jump_target(body(target), pc)

    def test_tail_references_reject_same_vma_resident_reference(self):
        # Resident code that builds an overlay address cannot show which overlay is loaded, so the
        # reference counts against every overlay's tail at that VMA, even where another overlay has a
        # function entry at the same address.
        regions = {r.name: r for r in workpkg.layout()[0]}
        glob, water, bridge = regions["global"], regions["overlay_water"], regions["overlay_bridge"]
        self.assertEqual(water.vma, bridge.vma)
        image = bytearray(workpkg.SIZE)
        target = water.vma + 0x100
        at = glob.start + 0x200
        hi, lo = (target + 0x8000) >> 16, target & 0xFFFF
        image[at:at + 4] = (0x3C040000 | hi).to_bytes(4, "big")              # lui a0, %hi(target)
        image[at + 4:at + 8] = (0x24840000 | lo).to_bytes(4, "big")          # addiu a0, a0, %lo(target)
        for scope in ("overlay_water", "overlay_bridge"):
            refs = workpkg.tail_references(bytes(image), scope, target, target + 8)
            self.assertEqual(len(refs), 1, scope)
            self.assertIn(f"{target:08X}", refs[0])
        # The same words name nothing in a range they do not reach.
        self.assertEqual(workpkg.tail_references(bytes(image), "overlay_water", target + 8, target + 16), [])

    def test_accept_tail_rejects_non_epilogue(self):
        f = self.tail_fixture("jump")
        # An extent cut before the loop's jump leaves `j` in the tail, though the ROM holds it too.
        f = self.tail_fixture("non-epilogue", extent_words=f["n"] // 4 - 2)
        with self.assertRaisesRegex(ValueError, "not an epilogue instruction"):
            self.accept(f)
        self.assertFalse((f["state"] / f["key"] / "match.c").exists())

    def test_accept_tail_rejects_overlap(self):
        f = self.tail_fixture("probe")
        nxt = 0x80001000 + f["n"] + 4
        f = self.tail_fixture("next", census_next=nxt)
        with self.assertRaisesRegex(ValueError, f"overlaps census entry {nxt:08X}"):
            self.accept(f)
        row = (f"{nxt:08X}", f"{nxt + 8:08X}", "u", "other", "match", "gcc", "global")
        f = self.tail_fixture("maintained", repo_rows=[row])
        with self.assertRaisesRegex(ValueError, "overlaps config/functions.tsv other"):
            self.accept(f)
        self.assertFalse((f["state"] / f["key"] / "match.c").exists())

    def test_assignments_and_selection(self):
        explicit = workpkg.exclusions()
        self.assertEqual(explicit["overlay_temple", "802EDF2C"]["owner"], "Astra")
        records = workpkg.native.records()
        # Reproduce the pre-Omega VIII fallback independently of current coverage.
        nonmatch = [("global", 0x8006A594, 0x8006A798)]
        self.assertEqual(workpkg.assigned("global", "8006A594", 64, {}, set(), set(), nonmatch),
                         ("Opus", "maintained nonmatch"))
        self.assertIsNone(workpkg.assigned("global", "8006A594", 64, {}, set(), set(), []))
        self.assertEqual(workpkg.assigned("global", "80001000", 600, {}, set(), set(), [])[0], "Opus")
        self.assertEqual(workpkg.assigned("global", "80001000", 64, {}, {("global", "80001000")}, set(), [])[0],
                         "Astra")
        self.check_selection(workpkg.select(), records)

    def test_last_bounded_candidate(self):
        # The default Task 6 queue reached zero with the floor test.
        # Replay that transition without changing the on-disk manifest.
        key = ("global", "8000BA60")
        records = workpkg.native.records()
        before = [r for r in records if (r["scope"], r["start"]) != key]
        self.assertEqual(len(before), len(records) - 1)
        with patch.object(workpkg.native, "records", return_value=before):
            plan = workpkg.select()
        self.check_selection(plan, before)
        self.assertEqual([(r["scope"], r["entry"], r["role"], r["bytes"]) for r in plan],
                         [(*key, "primary", 160)])
        self.assertEqual(workpkg.select(), [])

    def check_selection(self, plan, records):
        explicit = workpkg.exclusions()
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
