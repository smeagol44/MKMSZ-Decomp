"""Delta VII: production host probes, scheduling and lifetime fixtures, prototypes."""

import json
import shutil
import tempfile
import unittest
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
from unittest.mock import patch

import aurora_proto
import delta7
import delta7_oracles as o


class OracleTests(unittest.TestCase):
    def test_tier_model_follows_the_wiki_thresholds(self):
        self.assertEqual(o.tier_model(10, 84, 84), (0, 84))
        self.assertEqual(o.tier_model(10, 85, 85), (1, 85))
        self.assertEqual(o.tier_model(10, 7354, 7354), (9, 7354))
        self.assertEqual(o.tier_model(10, 200000, 200000), (9, 200000))
        # Stage 1 caps at 3350 (synthetic table): a clamp replaces the argument and the global.
        self.assertEqual(o.tier_model(1, 20000, 20000), (6, 3350))
        # No clamp: the argument decides even when the global differs.
        self.assertEqual(o.tier_model(0, 85, 0), (1, 0))

    def test_inventory_contract(self):
        lines = o.production_inventory(64)
        self.assertIn("inv mask 0 0 99", lines)                     # empty list leaves the output alone
        self.assertIn("inv mask 1023 10 0", lines)
        full = next(line for line in lines if line.startswith("inv insert 1023 "))
        self.assertTrue(full.startswith("inv insert 1023 0 "))     # full: nothing inserted
        self.assertEqual(o.sanitize([11, 12, 13, 46, 47, -1]), [-1, 12, -1, -1, 47, -1])

    def test_selection_contract(self):
        inv = [-1, 3, -1, 9] + [-1] * 6
        self.assertEqual(o.select(inv, 1, 1), (0x8000, 3, 6))
        self.assertEqual(o.select(inv, 3, 1), (0x4000, 3, 5))
        self.assertEqual(o.select(inv, 3, -1), (0x8000, 1, 4))

    def test_split_words_wraps_the_low_dot_product(self):
        t = o.Xform([[-32768] * 3] * 3, (0, 0, 0))
        v = (o.s32(0xFFFF8000),) * 3
        self.assertEqual(o.split_words(t, v)[0], o.s32((3 << 30) & 0xFFFFFFFF) >> 12)

    def test_pack_and_unpack_are_inverse_on_exact_values(self):
        vals = [i / 8.0 for i in range(-8, 8)]
        self.assertEqual(o.unpack16(o.pack16(vals)), vals)
        self.assertEqual(o.pack16([1.0 if i in (0, 5, 10, 15) else 0.0 for i in range(16)])[:2],
                         [0x00010000, 0x00000000])

    def test_binary32_product_differs_from_exact_arithmetic(self):
        left = [[-2682, 11904, -15020], [0, 0, 0], [0, 0, 0]]
        right = [[-1614, 0, 0], [-15214, 0, 0], [9654, 0, 0]]
        self.assertEqual(o.rot_product(left, right)[0][0], o.s16(-78560))
        self.assertEqual((-2682 * -1614 + 11904 * -15214 + -15020 * 9654) >> 12, -78561)

    def test_response_closed_form(self):
        frames = [j * 10**9 // 60 for j in range(120)]
        ev = 10**8                       # exactly on the boundary of tick 3: latched by tick 4
        r = o.response(frames, ev)
        self.assertEqual(r[0][0], r[1][0])                 # pose: no extra delay from interpolation
        self.assertEqual(r[1][2] - r[0][2] >= 33_333_333, True)

    def test_lifetime_scripts(self):
        lines = o.lifetime(64)
        ovl = [line for line in lines if line.startswith("ovl")]
        self.assertIn("stale_load/1", ovl[3])               # same bank reloaded: old reference is stale
        self.assertIn("other_bank/1", ovl[1])               # global table resolves the wrong overlay
        pal = [line for line in lines if line.startswith("pal bulk")]
        self.assertIn("1/512/2", pal[0])                    # the 512 palette survives bulk release

    def test_production_units_exist(self):
        for spec in o.PRODUCTION.values():
            for unit in spec["units"]:
                self.assertTrue((delta7.ROOT / unit).exists(), unit)


@unittest.skipUnless(shutil.which("gcc"), "host gcc not available")
class RunnerTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.tmp = Path(self.temp.name)

    def tearDown(self):
        self.temp.cleanup()

    def test_fixtures_match_their_oracles(self):
        for fixture, spec in delta7.FIXTURE_SET.items():
            with self.subTest(fixture=fixture):
                rec, _ = delta7.build_and_run(fixture, "gcc-m64-O2", self.tmp, True)
                if spec[4]:
                    self.assertTrue(rec.get("expected_rejection"), rec)
                    continue
                self.assertTrue(rec["execute"], rec.get("error"))
                self.assertTrue(rec["behavior"], rec.get("first"))

    def test_fixture_mutants_are_caught(self):
        for fixture, define, _ in delta7.MUTANTS:
            with self.subTest(define=define):
                rec, _ = delta7.build_and_run(fixture, "gcc-m64-O2", self.tmp, True, (define,))
                self.assertIs(rec["behavior"], False)

    def test_oracle_mutants_disagree_with_production(self):
        outputs = {}
        for fixture in ("production_inventory", "production_transform"):
            _, lines = delta7.build_and_run(fixture, "gcc-m64-O2", self.tmp, True)
            outputs[fixture] = [line for line in lines if not line.startswith("hazard")]
        for fixture, name, _, fn in o.oracle_mutants():
            with self.subTest(name=name):
                self.assertGreater(delta7.d6.compare(fn(64), outputs[fixture])["mismatched"], 0)

    def test_cli_with_one_configuration(self):
        out = self.tmp / "report.json"
        with redirect_stdout(StringIO()):
            status = delta7.main(["--config", "gcc-m64-O2", "--out", str(out)])
        report = json.loads(out.read_text())
        self.assertEqual(status, delta7.EXIT_OK, report["failures"])
        self.assertEqual(report["ladder"]["m64"]["delta7_functions"], 22)
        self.assertIn(report["ub_check"]["status"], ("reported", "unavailable"))


class UnrunnableTargetTests(unittest.TestCase):
    def test_a_target_without_a_loader_is_never_a_pass(self):
        with tempfile.TemporaryDirectory() as td, patch.object(delta7, "wine", return_value=None):
            if not shutil.which(delta7.MINGW):
                self.skipTest("MinGW-w64 not installed")
            ok, runnable, why = delta7.available("mingw-w64-O2", Path(td))
            self.assertTrue(ok)
            self.assertFalse(runnable)
            rec, lines = delta7.build_and_run("lifetime", "mingw-w64-O2", Path(td), runnable)
        self.assertTrue(rec["link"])
        self.assertIsNone(rec["behavior"])
        self.assertEqual(lines, [])

    def test_no_compiler_means_no_configuration(self):
        missing = {"absent": ("delta7-no-such-compiler", ["-O2"], [], "a compiler this host lacks")}
        with tempfile.TemporaryDirectory() as td, patch.object(delta7, "CONFIGS", missing), \
                redirect_stdout(StringIO()):
            out = Path(td) / "report.json"
            status = delta7.main(["--out", str(out)])
            report = json.loads(out.read_text())
        self.assertEqual(status, delta7.EXIT_NO_CONFIG)
        self.assertTrue(all(m["caught"] is None for m in report["mutants"]))


class PrototypeTests(unittest.TestCase):
    def test_prototypes_never_report_a_missing_dependency_as_passed(self):
        with patch.object(aurora_proto.shutil, "which", return_value=None), \
                patch.object(aurora_proto.Path, "exists", return_value=False):
            report = aurora_proto.run_all()
        self.assertEqual(report["core"]["status"], "unavailable")
        self.assertEqual(report["sdl2"]["status"], "unavailable")
        self.assertEqual(report["imgui"]["status"], "unavailable")

    @unittest.skipUnless(shutil.which("gcc"), "host gcc not available")
    def test_core_digest_is_independent_of_rate(self):
        with tempfile.TemporaryDirectory() as td:
            res = aurora_proto.core(Path(td))
        self.assertEqual(res["status"], "passed", res)
        self.assertEqual(len(res["digest"]), 1)


class CharacterManifestTests(unittest.TestCase):
    """The example's source is generated bytes, so the test needs no media."""

    def setUp(self):
        import aurora_character as ac
        self.ac = ac
        self.manifest = json.loads((delta7.ROOT / "experiments/delta7/character/example.json").read_text())
        self.donor = bytes((i * 131 + 7) & 0xFF for i in range(4096))

    def test_resolves_from_a_matching_file(self):
        res, key = self.ac.resolve(self.manifest, [b"unrelated", self.donor])
        self.assertEqual(sorted(res), ["body", "bolt"])
        self.assertEqual(res["bolt"], self.donor[2048:2176])
        self.assertEqual(len(key), 64)

    def test_a_different_file_is_not_accepted(self):
        bad = bytearray(self.donor)
        bad[300] ^= 1
        with self.assertRaises(self.ac.ManifestError):
            self.ac.resolve(self.manifest, [bytes(bad)])

    def test_cache_key_follows_the_manifest(self):
        _, a = self.ac.resolve(self.manifest, [self.donor])
        changed = json.loads(json.dumps(self.manifest))
        changed["moves"][0]["program"][1]["ticks"] = 7
        _, b = self.ac.resolve(changed, [self.donor])
        self.assertNotEqual(a, b)

    def test_strict_validation(self):
        def broken(edit):
            m = json.loads(json.dumps(self.manifest))
            edit(m)
            with self.assertRaises(self.ac.ManifestError):
                self.ac.validate(m)
        broken(lambda m: m.update(path="/tmp/rom.z64"))                                   # unknown key
        broken(lambda m: m["resources"].append(dict(m["resources"][0], id="BODY")))      # case collision
        broken(lambda m: m["resources"][0].update(offset=4000))                          # span outside
        broken(lambda m: m["moves"][0]["program"][1].update(ticks=6.5))                  # no floats
        broken(lambda m: m["moves"][0]["program"].append({"op": "poke_address", "addr": 1}))
        broken(lambda m: m["moves"][0]["program"][2].update(resource="missing"))

    def test_review_cases_are_rejected(self):
        """Mark's three accepted edits, plus missing and malformed parameters."""
        def broken(edit):
            m = json.loads(json.dumps(self.manifest))
            edit(m)
            with self.assertRaises(self.ac.ManifestError):
                self.ac.validate(m)
        broken(lambda m: m["moves"][0]["program"].__setitem__(2, {"op": "spawn_projectile"}))
        broken(lambda m: m["targets"].update(native=7))
        broken(lambda m: m.update(id="example-frost\n"))
        broken(lambda m: m["sources"][0].update(id="donor\n"))
        broken(lambda m: m["moves"][0]["program"][0].pop("loop"))                     # missing parameter
        broken(lambda m: m["moves"][0]["program"][0].update(loop=1))                  # bool expected
        broken(lambda m: m["moves"][0]["program"][1].update(ticks=-1))                # u16 range
        broken(lambda m: m["moves"][0]["program"][1].update(ticks=True))              # bool is not an integer
        broken(lambda m: m["moves"][0]["program"][2].update(speed=40000))             # s16 range
        broken(lambda m: m["moves"][0]["program"][3].update(event="teleported"))     # unknown event
        broken(lambda m: m["resources"][0].update(codec="lz"))
        broken(lambda m: m["sources"][0].update(sha256=m["sources"][0]["sha256"] + "\n"))
        broken(lambda m: m.update(display_name="Bad\nName"))
        broken(lambda m: m["moves"][0].pop("input"))
        # Opaque target bindings are accepted when they are objects.
        m = json.loads(json.dumps(self.manifest))
        m["targets"]["native"] = {"anything": [1, 2]}
        self.assertIs(self.ac.validate(m), m)
