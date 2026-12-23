"""ROM-free checks for the frozen backlog, boundary, source and data ledgers."""

from collections import Counter
from pathlib import Path
import struct
import unittest

from coverage_map import CONSTRAINED, production
from external_sdk import catalog
from frontier import identity
from large import annotate, refinements
from semantics import historical_digests
from source_tree import unit_migrations
from layout import digest, layout, rows, SIZE
from native import records
from packages import decode
from rsp_data import graphics
from review import balanced, boundary
from selector_data import relocate, BASE, TARGETS


class ReviewTests(unittest.TestCase):
    def test_frozen_backlog(self):
        checks = historical_digests()
        self.assertEqual(
            digest(b"".join(checks[:397])),
            "c1f8648177cf40f62acc522487765a4c31ec0b24d20c9ea736244528bf8c20f8",
        )
        path = Path("experiments/task6_baseline.tsv")
        self.assertEqual(
            digest(path.read_bytes()),
            "07a6151ac80b2192d2460114d767e93ed4ae88439e54522ee44302107c65e33f",
        )
        baseline = {identity(r): r for r in rows(path) if r["best"] == "0"}
        review = rows("experiments/task6_review.tsv")
        self.assertEqual(len(review), 629)
        self.assertEqual(set(map(identity, review)), set(baseline))
        self.assertEqual(sum(int(r["bytes"]) for r in review), 51188)
        matches = {
            (r["scope"], r["start"]): r for r in records() if r["status"] == "match"
        }
        promoted = [r for r in review if r["unit"] != "-"]
        self.assertEqual(
            Counter(r["tier"] for r in promoted),
            Counter(bounded=88, address=151, after_return=41),
        )
        for r in review:
            original = baseline[identity(r)]
            self.assertEqual(
                (r["bytes"], r["tier"]), (original["bytes"], original["tier"])
            )
        moves = unit_migrations()
        for r in promoted:
            body = matches[identity(r)]
            moved = moves.get(identity(r), {}).get("previous")
            self.assertIn(r["unit"], {body["unit"], moved})
            self.assertEqual(
                int(body["end"], 16) - int(body["start"], 16), int(r["bytes"])
            )
            self.assertIn(
                r["evidence"], {"bounded", "pointer-return", "flanked-return", "frame"}
            )

    def test_boundary(self):
        w = [0x27BDFFE8, 0xAFBF0010, 0x0C000000, 0, 0x8FBF0010, 0x03E00008, 0x27BD0018]
        self.assertTrue(balanced(w))
        self.assertFalse(balanced(w[:-1] + [0x27BD0020]))
        self.assertFalse(balanced(w[:4] + [0x8FBF0014] + w[5:]))
        r = dict(scope="global", entry="80001000", tier="address")
        self.assertEqual(
            boundary(
                r,
                w,
                {("global", 0x80001004): [("global", 0x80003000)]},
                {},
                (set(), set()),
            ),
            "interior-transfer",
        )
        self.assertEqual(boundary(r, w[-2:], {}, {}, (set(), set())), "weak")

    def test_large(self):
        report = rows("experiments/task6_large.tsv")
        expected = {
            identity(r)
            for r in rows("experiments/task6_baseline.tsv")
            if int(r["bytes"]) > 512
        }
        self.assertEqual(len(report), 407)
        self.assertEqual(set(map(identity, report)), expected)
        self.assertEqual(sum(r["after"] == "0" for r in report), 3)
        self.assertEqual(sum(r["split"] == "fresh" for r in report), 98)
        source = "    u16 x;\n    y = (x & 0xFFFF) + (x - 0x12);"
        self.assertIn(
            "u32 x;",
            dict(refinements(source, {"word_edits": 2, "changes": []}))["range"],
        )
        self.assertFalse(list(refinements(source, {"word_edits": 25})))

    def test_switch_targets(self):
        asm = "glabel test\n    lui $at, 0x800B\n    lw $v1, -0x4000($at)\n    jr $v1\n    nop\n"
        pc = 0x80002000
        table = pc + 8, 0x800AC000, [pc, pc, pc + 4]
        text = annotate(asm, pc, [table])
        self.assertEqual(text.count(".word .L80002000"), 2)
        self.assertEqual(text.count(".L80002000:"), 1)
        self.assertEqual(annotate(asm, pc, [(pc + 8, 0x800AC000, [pc - 4])]), asm)


class DataTests(unittest.TestCase):
    def test_dictionary(self):
        def pack(size, *codes):
            bits = "".join(f"{n:09b}" for n in codes)
            bits += "0" * (-len(bits) % 8)
            return struct.pack(">I", size) + int(bits, 2).to_bytes(
                len(bits) // 8, "big"
            )

        data, _, clears, width, special = decode(
            pack(5, 256, 65, 258, 256, 66, 67, 257)
        )
        self.assertEqual((data, clears, width, special), (b"AAABC", 2, 9, 1))
        for bad in [pack(1, 258, 257), pack(1, 65), pack(0, 65, 257), pack(2, 65, 257)]:
            with self.assertRaises(ValueError):
                decode(bad)

    def test_graphics_regions(self):
        regions = layout()[0]
        task, loads = graphics(regions).values()
        self.assertEqual(
            (task[0], len(task[1]), loads[0], len(loads[1])), (8, 32, 0, 40)
        )
        self.assertEqual(
            struct.unpack_from(">IHH", loads[1], 32), (0x1358, 0x6F, 0x18C0)
        )
        self.assertEqual(
            sum(size + 1 for _, size, _ in struct.iter_unpack(">IHH", loads[1])), 0x13C8
        )

    def test_selector_slots(self):
        regions = {r.name: r for r in layout()[0]}
        region = regions["resident_data_1"]
        data = b"\xff" * (region.end - region.start)
        rebuilt, n = relocate(region, data, regions["global"])
        i = BASE - region.vma
        self.assertEqual(n, 100)
        self.assertEqual(rebuilt[:i] + rebuilt[i + n :], data[:i] + data[i + n :])
        ptrs = struct.unpack_from(">25I", rebuilt, i)
        self.assertEqual({i: v for i, v in enumerate(ptrs) if v}, TARGETS)

    def test_sdk_and_producers(self):
        sdk = rows("config/sdk_external.tsv")
        self.assertEqual(
            Counter(r["profile"] for r in sdk), Counter({"stock": 71, "revised": 8, "stock+asm": 18, "revised+asm": 7})
        )
        self.assertEqual(sum(int(r["size"]) for r in sdk), 24272)
        self.assertEqual(len(catalog()), len({r["start"] for r in catalog()}))
        self.assertEqual(
            CONSTRAINED, {"text_width", "shinnok_amulet", "controller_clone_alloc", "effect_play_at_copied_position"}
        )
        counts = Counter(cpu=32, binary=SIZE - 44)
        r = dict(
            scope="global",
            start="80002000",
            end="8000200C",
            name="text_width",
            status="match",
        )
        m = dict(r, start="8000200C", end="80002010", status="nonmatch")
        ledger = dict(
            production(counts, {("global", 0x80002000): (12, None)}, [r, m], "mixed")
        )
        self.assertEqual(ledger["nonmatching_c_asm_fallback"], 4)
        self.assertEqual(ledger["generated_asm"], 28)
        self.assertEqual(ledger["constrained_c"], 12)
        self.assertEqual(sum(ledger.values()), SIZE)
