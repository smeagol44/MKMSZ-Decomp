import json
import struct
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from coverage_map import external, subsystem
from frontier import classify, identity, shape, slice_at
from semantics import historical_digests
from source_tree import unit_migrations
from layout import Region, digest, rows
from native import records
from rtl import unpin
from scale import dependencies, options, search, signatures
from sdk_exact import clear_variant, independent, pair, relocate


class FrontierTests(unittest.TestCase):
    def test_queue_and_first_pass(self):
        plan = rows("config/frontier_task5.tsv")
        queued = {identity(r): r for r in plan if r["split"] != "-"}
        self.assertEqual(len(set(map(identity, plan))), 2495)
        self.assertEqual(len(queued), 2172)
        self.assertEqual(sum(int(r["bytes"]) > 512 for r in queued.values()), 412)
        prior = set(map(identity, rows("config/queue_task2.tsv")))
        first = rows("experiments/task5_first.tsv")
        self.assertEqual(len(first), len(queued))
        self.assertEqual(set(map(identity, first)), set(queued))
        for r in first:
            for key in ("bytes", "tier", "split"):
                self.assertEqual(r[key], queued[identity(r)][key])
        fresh = [r for r in first if r["split"] == "fresh"]
        self.assertFalse(prior.intersection(map(identity, fresh)))
        self.assertTrue(all(r["tier"] == "bounded" for r in fresh))
        self.assertEqual(len(fresh), 160)
        self.assertEqual(sum(int(r["bytes"]) > 512 for r in fresh), 98)
        self.assertEqual(sum(r["best"] == "0" for r in fresh), 16)
        self.assertEqual(sum(r["best"] == "0" for r in first), 709)

    def test_quarantine(self):
        r = dict(
            entry="80000450",
            bytes=8,
            evidence="call",
            shared_bytes=0,
            open_edges=1,
            ranges="80000450-80000458",
            **{"class": "direct_or_documented"},
        )
        self.assertEqual(classify(r, 0), "open")
        self.assertEqual(classify(r, 1), "bounded")
        self.assertEqual(classify(dict(r, shared_bytes=4), 1), "shared")
        self.assertEqual(classify(dict(r, ranges=""), 1), "fragmented")
        self.assertEqual(classify(dict(r, evidence="call,match"), 1), "maintained")
        self.assertEqual(
            classify(dict(r, **{"class": "after_return"}), 1), "after_return"
        )

    def test_banks_and_shapes(self):
        a, b = (
            Region(i, i + 8, "cpu", "overlay_" + n) for i, n in [(0, "a"), (8, "b")]
        )
        data = struct.pack(">4I", 0x24840001, 0x0C000010, 0x24A50002, 0x0C000014)

        def take(r, n):
            return slice_at(
                data, {r.name: r}, dict(scope=r.name, entry=f"{r.vma:X}", bytes=n)
            )

        self.assertNotEqual(take(a, 8), take(b, 8))
        self.assertEqual(shape(take(a, 8)), shape(take(b, 8)))
        with self.assertRaises(ValueError):
            take(a, 12)

    def test_cached_failure_and_invalidation(self):
        with tempfile.TemporaryDirectory() as t, patch("scale.ROOT", Path(t)):
            folder = Path(t) / "global_80000450"
            folder.mkdir()
            asm = "glabel func_80000450"
            job = ("global", "80000450", bytes(8), asm, "context1")
            (folder / "input.s").write_text(asm)
            info = dict(
                key="context1", score=None, files={"input.s": digest(asm.encode())}
            )
            (folder / "result.json").write_text(json.dumps(info))
            self.assertEqual(search(job), (info, True))
            with patch("scale.generate", side_effect=RuntimeError("cache miss")), patch(
                "native.OUT"
            ), patch("native.run"):
                with self.assertRaisesRegex(RuntimeError, "cache miss"):
                    search((*job[:-1], "context2"))
                (folder / "input.s").write_text("damaged")
                with self.assertRaisesRegex(RuntimeError, "cache miss"):
                    search(job)

    def test_transfer_and_qualified_access(self):
        asm = "    jal func_80028794\n    nop\n"
        self.assertEqual(dependencies(asm + asm), ["80028794"])
        self.assertIn("void func_80028794(", signatures()["80028794"])
        code = "extern u16 D_800BF2EE;\n    if (D_800BF2EE & 1) f();"
        seq = "    lui $v0, 0x800C\n    addiu $v0, $v0, -0xD12\n    lhu $v0, 0x0($v0)\n"
        self.assertIn(
            "*(volatile u16 *)&D_800BF2EE", dict(options(code, seq))["qualified_read"]
        )
        self.assertEqual(list(options(code, asm)), [])


class EvidenceTests(unittest.TestCase):
    def test_prior_hashes_and_reviews(self):
        checks = historical_digests()
        self.assertEqual(
            digest(b"".join(checks[:305])),
            "5be33a1dd1c64d1b80a71733c14a45ee4897812f60c3b5b7d67add714af0742e",
        )
        pending = rows("experiments/task4_review.tsv")
        self.assertEqual(len(set(map(identity, pending))), 78)
        self.assertEqual(sum(int(r["bytes"]) for r in pending), 11664)
        matches = {
            (r["scope"], r["start"]): r for r in records() if r["status"] == "match"
        }
        moves = unit_migrations()
        for r in pending:
            body = matches[identity(r)]
            moved = moves.get(identity(r), {}).get("previous")
            self.assertIn(r["unit"], {body["unit"], moved})
            self.assertEqual(
                int(body["end"], 16) - int(body["start"], 16), int(r["bytes"])
            )

    def test_sdk_evidence(self):
        entries = rows("config/sdk_verified.tsv")
        self.assertEqual(len(entries), 49)
        self.assertEqual(sum(int(r["size"]) for r in entries), 13416)
        variant = [r for r in entries if r["profile"] == "I+clear"]
        self.assertEqual(
            [r["start"] for r in variant], ["80094E00", "80094F7C", "80095040"]
        )
        for a, b in zip(variant, variant[1:]):
            self.assertEqual(int(a["start"], 16) + int(a["size"]), int(b["start"], 16))
        with self.assertRaises(ValueError):
            clear_variant("unsupported source revision")
        queue = next(r for r in entries if r["start"] == "8008ECA0")
        self.assertIn(
            queue["sha256"] + " global/osCreateMesgQueue",
            Path("config/matches.sha256").read_text(),
        )

    def test_sdk_fixups(self):
        self.assertIsNone(independent({("self", 123)}, "self"))
        self.assertIsNone(independent({("other", 123), ("third", 124)}, "self"))
        self.assertEqual(independent({("self", 123), ("other", 124)}, "self"), 124)
        for base in (0x80007FFF, 0x80008000, 0x800A8FE0):
            hi = relocate(0x3C020000, 5, base, 4)
            lo = relocate(0x24420000, 6, base, 4)
            self.assertEqual(pair(hi, lo), base + 4)
        self.assertEqual(relocate(0x0C000000, 4, 0x80000450, 4), 0x0C000115)
        with self.assertRaises(ValueError):
            relocate(0, 4, 0x80000451, 0)

    def test_outside_frame_evidence(self):
        code = struct.pack(
            ">5I", 0x27BDFFE0, 0xAFBF001C, 0x8FBF001C, 0x03E00008, 0x27BD0020
        )
        r = Region(0, len(code), "binary", "test")
        self.assertEqual(list(external(code, r)), [("test", "0000000C", "00000000")])
        self.assertIsNone(list(external(code[:-1] + b"\x10", r))[0][2])
        self.assertFalse(list(external(code, Region(0, 16, "binary", "test"))))

    def test_register_experiment(self):
        source = Path("src/n64/resident/combat/shinnok_amulet.c").read_text()
        self.assertEqual(unpin(source, 15), source)
        self.assertNotIn("__asm__", unpin(source, 0))
        self.assertEqual(unpin(source, 3).count("__asm__"), 2)
        self.assertNotIn("__asm__", Path("src/n64/resident/render/resources.c").read_text())

    def test_disjoint_units(self):
        groups = list(
            subsystem(records(), {r["start"] for r in rows("config/sdk.tsv")})
        )
        self.assertEqual(sum(g[2] for g in groups), len(records()))
        self.assertEqual(
            sum(g[3] for g in groups),
            sum(
                int(r["end"], 16) - int(r["start"], 16)
                for r in records()
                if r["status"] == "match"
            ),
        )
        self.assertNotIn("other", [g[0] for g in groups])
