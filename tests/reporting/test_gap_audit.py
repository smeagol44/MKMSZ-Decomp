"""Invented banks, caller graphs and allocation sequences only."""

import struct
import unittest

from clone_uses import first_use, scan
from gap_audit import evidence, history, partition, route, second_step, support, target_gap
from layout import Region


class InventoryTests(unittest.TestCase):
    def test_goal_rounds_to_an_instruction(self):
        self.assertEqual(target_gap(811908, 567004), (649528, 82524))
        self.assertEqual(target_gap(811908, 721472, 90), (730720, 9248))
        for goal in (0, 101, 88.5):
            with self.assertRaises(ValueError):
                target_gap(811908, 721472, goal)
        self.assertEqual(target_gap(20, 20), (16, 0))
        with self.assertRaises(ValueError):
            target_gap(40, 11)

    def test_scope_shared_and_partial_ownership(self):
        regions = [Region(0, 16, "cpu", "overlay_east"), Region(16, 32, "cpu", "overlay_west")]
        start = regions[0].vma

        def span(bank, i, j, owners):
            return dict(scope=bank, start=f"{start+i:08X}", end=f"{start+j:08X}", owners=owners)

        label = f"{start:08X}"
        east, west = (r.name for r in regions)
        ownership = [span(east, 0, 8, label), span(east, 8, 12, ""),
                     span(east, 12, 16, "a,b"), span(west, 0, 16, label)]
        manifest = [dict(span(east, 0, 8, label), status="match")]
        fixed, remaining = partition(regions, ownership, manifest, [], [])
        self.assertEqual(fixed, {"exact": 8, "shared": 4, "unowned": 4})
        self.assertEqual(remaining, {(west, label): 16})
        ledger = [dict(scope=bank, entry=label) for bank in (east, west)]
        self.assertEqual(list(history(manifest, ledger)), [(west, label)])
        with self.assertRaises(ValueError):
            history(manifest, ledger * 2)
        for invalid in (ownership[:-1], ownership * 2):
            with self.assertRaises(ValueError):
                partition(regions, invalid, manifest, [], [])
        with self.assertRaises(ValueError):
            partition(regions, ownership, manifest * 2, [], [])

    def test_matched_sites_include_only_the_right_bank(self):
        edge = dict(scope="overlay_east", site="802F1000", entry="802F0F80",
                    kind="call", target="8002830C")
        setup = dict(scope="overlay_east", site=edge["site"], owner="overlay_east", entry="802F1250")
        restart = dict(scope="overlay_west", caller="802F0F80", site="802F1070",
                       owner="global", target="80001000")
        sources, risks, _ = evidence([edge], [setup], [restart])
        east = {("overlay_east", "802F0F80")}
        key = ("overlay_east", "802F1250")
        self.assertEqual(support(sources[key], east), ["overlay_east/802F1000/process"])
        self.assertFalse(support(sources[key], {("overlay_west", "802F0F80")}))
        self.assertFalse(support(sources["global", "80001000"], east))
        self.assertEqual(risks["overlay_east", "802F0F80"], {"clone"})

    def test_no_circular_or_transitive_credit(self):
        a, b, c = (("global", pc) for pc in ("1000", "2000", "3000"))
        plan = {a: "anchored", b: "entry-review", c: "entry-review"}
        edges = {b: {(a, "1008", "call"), (c, "3008", "call")}, c: {(b, "2008", "call")}}
        self.assertEqual(second_step(plan, edges), {b: ["global/1000"], c: []})
        for excluded in ("hold", "reserved", "flow-review"):
            self.assertFalse(second_step({**plan, a: excluded}, edges)[b])

    def test_priorities_do_not_clear_holds(self):
        entry = dict(scope="global", entry="80001000", ranges="80001000-80001010",
                     open_edges=0, shared_bytes=0, bytes=16)
        for change, size, note, anchor, risk, result in (
                ({}, 16, "manual-review", True, True, "hold"),
                ({"open_edges": 1}, 16, "", True, False, "flow-review"),
                ({}, 12, "", True, False, "extent-review"),
                ({}, 16, "", False, False, "entry-review"),
                ({}, 16, "", True, True, "contract-review"),
                ({}, 16, "", True, False, "anchored")):
            self.assertEqual(route({**entry, **change}, size, note, anchor, risk), result)


class ResultUseTests(unittest.TestCase):
    def test_copy_survives_overwrite_and_always_slot(self):
        # Move v0 into t0, replace v0, store through t0 in the next jal slot.
        words = [0x00404021, 0x24020001, 0x0C000001, 0xAD02FFF0]
        self.assertEqual(first_use(words), ("store", 3, -16, True))
        self.assertEqual(first_use([0x8C430010]), ("load", 0, 16, False))
        self.assertEqual(first_use([0xAC820010])[0], "other-use")  # v0 is data
        self.assertEqual(first_use([0x24020001, 0xAC400010])[0], "overwritten")

    def test_do_not_follow_branch_or_guess_past_limit(self):
        store = 0xAC400010
        self.assertEqual(first_use([0x10000002, 0, store])[0], "control")
        self.assertEqual(first_use([0x50800001, store])[0], "control")  # likely
        # An old copy in ra cannot survive the link before the delay slot.
        self.assertNotEqual(first_use([0x0040F821, 0x04110002, 0xAFE00004])[0], "store")
        self.assertEqual(first_use([0x10400001, store])[0], "other-use")
        self.assertEqual(first_use([0] * 16 + [store])[0], "limit")

    def test_scan_excludes_own_delay_and_next_body(self):
        region = Region(0, 16, "cpu", "overlay_east")
        entry = f"{region.vma:08X}"
        key = region.name, entry
        edge = dict(scope=region.name, entry=entry, site=entry, kind="call", target="8002830C")
        row = dict(bytes=12, ranges=f"{entry}-{region.vma+12:08X}", shared_bytes=0)
        blob = struct.pack(">4I", 0x0C00A0C3, 0xAC400008, 0, 0xAC400010)
        args = [blob, [region], {key: row}, [edge], {key}]
        result, = scan(*args)
        self.assertEqual(result[3], "limit")
        with self.assertRaisesRegex(ValueError, "wrong allocation site"):
            list(scan(bytes(16), *args[1:]))
