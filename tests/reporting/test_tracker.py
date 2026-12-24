"""No game files, toolchain, network or browser required."""
import copy
import json
import os
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from layout import Region, layout, rows
from progress_treemap import Block, partition_blocks
import tracker_data as tracker


class TrackerTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = tracker.snapshot()
        cls.current = tracker.dashboard.current()

    def test_temple_execution(self):
        r = self.data["temple_execution"]
        self.assertEqual(r["steps"], 4461)
        row = dict(scope="global", start="80000400", name="none", fetches=1)
        for invalid in (dict(baseline=0), dict(matched_fetches=r["interpreted"]+1),
                        dict(steps=1), dict(revision="main"), dict(top=[row]*2),
                        dict(exact_functions=r["lifted_functions"]+1),
                        dict(lifted_mismatches=1), dict(lifted_compared=0), dict(method="temple-v1"),
                        dict(unrecovered=[row])):
            with patch.object(Path, "read_text", return_value=json.dumps(r | invalid)):
                with self.assertRaises(ValueError):
                    tracker.temple_execution()

    def test_campaign_execution(self):
        r = self.data["campaign_execution"]
        self.assertEqual(r["steps"], 37376)
        self.assertEqual(r["method"], "campaign-v3")
        # Whatever the current record interprets, one that interprets some code
        # stays valid, and so do its negative controls.
        top = [dict(scope="global", start="80000400", name="one", fetches=40),
               dict(scope="overlay_wind", start="802F0E7C", name="two", fetches=20)]
        r = r | dict(interpreted=100, matched_fetches=60, interpreted_entries=3, interpreted_functions=2,
                     mixed_functions=1, top=top,
                     unrecovered=[dict(scope="global", start="80000500", end="80000600", fetches=40)])
        with patch.object(Path, "read_text", return_value=json.dumps(r)):
            self.assertEqual(tracker.temple_execution(True), r)
        for invalid in (dict(method="temple-v4"), dict(steps=37090), dict(lifted_mismatches=1),
                        dict(interpreted=0), dict(top=[]), dict(top=top[::-1]), dict(lifted_live=r["lifted_available"]+1),
                        dict(top=[r["top"][0] | {"scope": "overlay_missing"}] + r["top"][1:]),
                        dict(unrecovered=[dict(scope="global", start="80000400", end="80000500", fetches=r["interpreted"]+1)])):
            with patch.object(Path, "read_text", return_value=json.dumps(r | invalid)):
                with self.assertRaises(ValueError):
                    tracker.temple_execution(True)

    def test_snapshot(self):
        s = self.data
        self.assertEqual(s["coverage"]["size"], s["composition"]["match"])
        self.assertEqual(s["storage"]["cpu"], sum(s["composition"].values()))
        self.assertEqual(sum(s["storage"].values()), tracker.SIZE)
        self.assertEqual(s["history"][-1]["size"], s["coverage"]["size"])
        self.assertEqual(sum(r["maintained"] for r in s["scopes"]), s["coverage"]["maintained"])
        self.assertFalse(s["published"])
        self.assertIsNone(s["activity"])
        w, h = s["map"][2:]
        for scope in s["scopes"]:
            for t in scope["tiles"]:
                for key, denominator in (("box", s["coverage"]["total"]), ("zoom", scope["size"])):
                    self.assertAlmostEqual(t[key][2]*t[key][3]/(w*h),
                                           (t["end"]-t["start"])/denominator, places=8)

    def test_reviewed_alias_and_overlay_identity(self):
        regions = [Region(0x1000, 0x1020, "cpu", "global"),
                   Region(0x1200, 0x1208, "cpu", "overlay_a"), Region(0x1300, 0x1308, "cpu", "overlay_b")]
        a, b = regions[0].vma, regions[1].vma
        entries = [Block("global", a, a+8, "queue", "match"),
                   Block("global", a, a+8, "alias", "sdk"),
                   Block("overlay_a", b, b+8, "one", "match"),
                   Block("overlay_b", b, b+4, "two", "nonmatch")]
        result = partition_blocks(regions, entries)
        self.assertEqual(result["overlay_a"][0].name, "one")
        self.assertEqual(result["overlay_b"][0].name, "two")
        self.assertEqual([t.status for t in result["global"]], ["match", "gap"])
        for start in (a+4, a-4):
            with self.assertRaises(ValueError):
                partition_blocks(regions, entries+[Block("global", start, start+8, "bad", "sdk")])

    def test_export_drift(self):
        for field in ("matched", "count", "maintained", "size"):
            scopes = copy.deepcopy(self.data["scopes"])
            scopes[0][field] += 1
            with self.assertRaises(ValueError):
                tracker.validate(scopes, self.current, layout()[0])
        scopes = copy.deepcopy(self.data["scopes"])
        scopes[0]["tiles"][1]["start"] -= 4
        with self.assertRaises(ValueError):
            tracker.validate(scopes, self.current, layout()[0])

    def test_history_drift_and_denominator_changes(self):
        records = rows(tracker.dashboard.HISTORY)
        records[-1]["functions"] = str(self.current[0]+1)
        with self.assertRaises(ValueError):
            tracker.history(records, self.current)
        raw = [dict(milestone="A", functions="2", matching_bytes="16", mapped_cpu_bytes="32", pr=""),
               dict(milestone="B", functions="1", matching_bytes="8", mapped_cpu_bytes="64", pr="2")]
        self.assertEqual([r["total"] for r in tracker.history(raw, (1, 8, 64))], [32, 64])
        raw[0]["mapped_cpu_bytes"] = "0"
        with self.assertRaises(ValueError):
            tracker.history(raw, (1, 8, 64))

    def test_stale_graphic(self):
        with patch.object(tracker.dashboard, "render", return_value="stale"):
            with self.assertRaisesRegex(ValueError, "stale"):
                tracker.snapshot()

    def test_unknown_is_not_zero_and_script_is_inert(self):
        text = "</script><script>alert(1)</script>&\u2028"
        raw = tracker.serialize(dict(message=text, unknown=None, measured=0))
        self.assertNotIn("<", raw)
        self.assertNotIn("&", raw)
        obj = json.loads(raw.split("=", 1)[1][:-2])
        self.assertEqual(obj["message"], text)
        self.assertEqual(obj["measured"], 0)
        self.assertIsNone(obj["unknown"])

    def test_optional_data_and_offline_build(self):
        with patch.object(tracker, "receipts", side_effect=FileNotFoundError), \
             patch.object(tracker, "github", side_effect=TimeoutError), \
             patch.dict(os.environ, SOURCE_DATE_EPOCH="1000000000"):
            first = tracker.snapshot(enrich=True)
            self.assertIsNone(first["receipts"])
            self.assertIsNone(first["activity"])
            self.assertEqual(tracker.serialize(first), tracker.serialize(tracker.snapshot()))
        with tempfile.TemporaryDirectory() as directory:
            dest = Path(directory)
            tracker.build(first, dest)
            self.assertEqual({p.name for p in dest.iterdir()}, {*tracker.ASSETS, "snapshot.js"})
            (dest/"other").touch()
            with self.assertRaises(ValueError):
                tracker.build(first, dest)

    def test_candidate_filter(self):
        remaining = tracker.gaps(self.data["scopes"])
        leads = tracker.pairs(remaining)["leads"]
        for lead in leads:
            start = int(lead["address"], 16)
            self.assertTrue(any(a <= start < start+lead["size"] <= b for a,b in remaining[lead["scope"]]))
        none = dict.fromkeys(remaining, ())
        self.assertEqual(tracker.pairs(none)["leads"], [])
        self.assertEqual(tracker.holds(none), [])

    def test_sensitive_paths_and_unknown_receipt_fields(self):
        for path in ("/home/example/input", r"C:\Users\example\input"):
            with self.assertRaisesRegex(ValueError, "private path"):
                tracker.serialize(dict(path=path))
        example = tracker.receipts()
        example["suite"]["unreviewed"] = "unexpected"
        with patch.object(Path, "read_text", return_value=json.dumps(example)):
            self.assertIsNone(tracker.optional("invalid receipt", tracker.receipts))

    def test_portability_history_is_validated(self):
        rows = tracker.portability()
        self.assertTrue(rows and all(r["layout_only_64"] <= r["rejected_64"] <= r["units"] for r in rows))
        original = tracker.rows
        for field, value in (("milestone", "Unknown"), ("method", "delta 4"), ("rejected_64", "-1"),
                             ("revision", "18f88d0")):
            def edited(path, field=field, value=value):
                result = original(path)
                if Path(path) == tracker.PORTABILITY:
                    result[0] = dict(result[0], **{field: value})
                return result
            with patch.object(tracker, "rows", side_effect=edited):
                self.assertIsNone(tracker.optional("broken portability", tracker.portability), field)

    def test_native_readiness_history_is_validated(self):
        rows = tracker.native_readiness()
        self.assertTrue(rows and all(r["linked_64"] <= r["link_closed_64"] <= r["compile_host_64"] <= r["units"]
                                     for r in rows))
        self.assertTrue(all(r["function_closed_functions_64"] >= r["link_closed_functions_64"] for r in rows))
        original = tracker.rows
        for field, value in (("pr", "0"), ("method", "delta 8"), ("link_closed_64", "99999"),
                             ("revision", "57b89dc"), ("function_closed_functions_32", "1")):
            def edited(path, field=field, value=value):
                result = original(path)
                if Path(path) == tracker.NATIVE:
                    result[0] = dict(result[0], **{field: value})
                return result
            with patch.object(tracker, "rows", side_effect=edited):
                self.assertIsNone(tracker.optional("broken native readiness", tracker.native_readiness), field)

    def test_dependency_core_history_is_validated(self):
        rows = tracker.dependency_core()
        self.assertTrue(rows and all(r["closed_v2_64"] <= r["closed_ceiling_64"] <= r["closed_all_64"] for r in rows))
        self.assertTrue(all(r["function_core_functions"] <= r["unit_core_functions"] for r in rows))
        original = tracker.rows
        for field, value in (("pr", "0"), ("method", "delta 9"), ("closed_ceiling_64", "99999"),
                             ("revision", "3c0c3a9"), ("full_link_64", "2"), ("unit_core_distinct", "999")):
            def edited(path, field=field, value=value):
                result = original(path)
                if Path(path) == tracker.DEPENDENCY:
                    result[0] = dict(result[0], **{field: value})
                return result
            with patch.object(tracker, "rows", side_effect=edited):
                self.assertIsNone(tracker.optional("broken dependency core", tracker.dependency_core), field)

    def test_platform_foundations_history_is_validated(self):
        rows = tracker.platform_foundations()
        self.assertTrue(rows and all(r["closed_none_64"] <= r["closed_compat_64"] <= r["closed_ceiling_64"] for r in rows))
        self.assertTrue(all(r["wasm_mismatch_v3"] <= r["wasm_mismatch_v2"] for r in rows))
        original = tracker.rows
        for field, value in (("pr", "0"), ("method", "delta 10"), ("closed_compat_64", "99999"),
                             ("revision", "7ccbfe4"), ("wasm_mismatch_v3", "999"), ("links_32", "99")):
            def edited(path, field=field, value=value):
                result = original(path)
                if Path(path) == tracker.PLATFORM:
                    result[0] = dict(result[0], **{field: value})
                return result
            with patch.object(tracker, "rows", side_effect=edited):
                self.assertIsNone(tracker.optional("broken platform foundations", tracker.platform_foundations), field)

    def test_public_metadata_is_limited_to_this_revision(self):
        expected = self.data["sha"]
        runs = [{"head_sha": expected, "id": 7, "conclusion": "success", "actor": "private"},
                {"head_sha": "0"*40, "id": 8, "conclusion": "failure"}]
        prs = [{"number": 10, "draft": True, "body": "private"}]
        from io import BytesIO
        fixtures = [BytesIO(json.dumps(raw).encode()) for raw in (prs, {"workflow_runs": runs})]
        with patch.object(tracker.urllib.request, "urlopen", side_effect=fixtures):
            activity = tracker.github(expected)
        self.assertEqual(activity["prs"], [dict(number=10, draft=True)])
        self.assertEqual(activity["runs"], [dict(id=7, result="success")])

    def test_preview_cannot_publish(self):
        with patch.dict(os.environ, GITHUB_REF="refs/pull/99/merge"):
            with self.assertRaisesRegex(ValueError, "clean main"):
                tracker.snapshot(published=True)
