"""Control-flow regressions and consistency of published metadata, without images."""

import json
import unittest
from collections import Counter
from pathlib import Path

from census import JR_RA, detached_returns, switch, transfer, walk
from layout import layout, rows
from native import records
from refine import features, score
from tune import distance
from units import verify_units


class FlowTests(unittest.TestCase):
    def test_likely_and_slot_entry(self):
        # One path executes the slot conditionally, another targets it directly.
        code = {0: 0x50400002, 4: 0, 8: 0x1000FFFE, 12: 0, 16: JR_RA, 20: 0}
        body, edges = walk(code, 0, set(), {})
        self.assertEqual(edges[0], (0, "branch", 12, "taken"))
        self.assertIn((8, "branch", 4, "always"), edges)
        self.assertEqual(body, set(code))

    def test_external_jump(self):
        body, edges = walk({0: 0x08000003, 4: 0, 8: 0, 12: JR_RA, 16: 0}, 0, {12}, {})
        self.assertEqual(body, {0, 4})
        self.assertEqual(edges, [(0, "tail_candidate", 12, "always")])

    def test_indirect_and_exceptions(self):
        self.assertEqual(transfer(0, 0x0320F809), ("jalr", None, "always", True))
        self.assertEqual(transfer(0, 0x42000018), ("eret", None, "none", False))
        self.assertEqual(transfer(0, 0x04330001), ("bal", 8, "taken", True))
        self.assertEqual(transfer(0, 0x45030001), ("branch", 8, "taken", True))
        self.assertIsNone(transfer(0, 0x04080000))  # tgei is not a branch
        self.assertEqual(walk({0: JR_RA}, 0, set(), {})[1][0][1], "missing_slot")

    def test_switch_requires_whole_vector(self):
        seq = (
            0x2C820002,
            0x10400004,
            0x00041080,
            0x3C018001,
            0x00220821,
            0x8C220000,
            0x00400008,
            0,
            JR_RA,
            0,
            JR_RA,
            0,
        )
        code = {i * 4: w for i, w in enumerate(seq)}
        self.assertIsNone(switch(code, 24, {0x80010000: 32}))
        self.assertIsNone(switch(code, 24, {0x80010000: 32, 0x80010004: 48}))
        base, targets = switch(code, 24, {0x80010000: 32, 0x80010004: 40})
        self.assertEqual(base, 0x80010000)
        body, edges = walk(code, 24, set(), {24: targets})
        self.assertEqual(body, {24, 28, 32, 36, 40, 44})
        self.assertEqual(sum(k == "case" for _, k, _, _ in edges), 2)

    def test_detached_epilogue(self):
        for pair in [(JR_RA, 0x27BD0018), (0x27BD0018, JR_RA, 0)]:
            code = {i * 4: w for i, w in enumerate((0x8FBF0010,) + pair)}
            self.assertEqual(detached_returns(code, {}), set(code))
            self.assertFalse(detached_returns(code, {0: {0}}))

    def test_dataflow_and_calls(self):
        a = features([0x24040001, 0xAC830010, 0x0C000004])
        b = features([0x24040001, 0xAC830010, 0x0C000008])
        other = features([0x24040002, 0x8C830014, 0x0C00000C])
        anchors = {0x80000010: 0x80000020}
        self.assertEqual(score(a, b, anchors), (1.0, 1))
        self.assertLess(score(a, other, anchors)[0], 1.0)
        self.assertEqual(distance(b"1234abcd", b"1234----abcd"), 1)


class ManifestTests(unittest.TestCase):
    def test_scope_partition(self):
        snapshot = json.loads(Path("config/census.json").read_text())
        regions = {r.name: r for r in layout()[0] if r.role == "cpu"}
        total = snapshot.pop("total")
        self.assertEqual(set(snapshot), set(regions))
        for scope, r in regions.items():
            self.assertEqual(
                sum(snapshot[scope]["bytes"].values()), r.end - r.start + 80 * (scope == "global")
            )
        for k in ("entries", "bytes", "edges"):
            self.assertEqual(sum((Counter(v[k]) for v in snapshot.values()), Counter()), total[k])
        exact = [r for r in records() if r["status"] == "match"]
        from external_sdk import catalog
        sdk = catalog() + rows("config/context.tsv")
        extents = {(r["scope"],r["start"]):int(r["end"],16)-int(r["start"],16) for r in exact}
        for r in sdk:
            key = ("global",r["start"])
            self.assertEqual(extents.setdefault(key,int(r["size"])), int(r["size"]))
        self.assertEqual(total["reviewed_functions"], len(extents))
        self.assertEqual(
            total["reviewed_bytes"],
            sum(extents.values()),
        )

    def test_stage_banks(self):
        catalog = rows("config/pickups.tsv")
        self.assertEqual(sum(int(r["count"]) for r in catalog), 84)
        self.assertEqual(
            {r["scope"] for r in catalog}, {r["scope"] for r in rows("config/overlays.tsv")}
        )
        starts = {r.start for r in layout()[0] if r.role == "binary"}
        for r in catalog:
            self.assertIn(int(r["resource"], 16), starts)
            self.assertLessEqual(int(r["count"]), 24)

    def test_contiguous_linking(self):
        self.assertGreaterEqual(verify_units(), 11)
