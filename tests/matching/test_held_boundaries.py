"""Synthetic census rows and words only. No game input or private packages."""

import csv
import io
from pathlib import Path
import struct
import tempfile
import unittest
from unittest.mock import patch

import extent
import held_boundaries as held
from census import JR_RA
from layout import BASE, DELTA, layout


class HeldBoundaryTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.out = Path(tmp.name)
        for module in (extent, held):
            self.enterContext(patch.object(module, "OUT", self.out))
        self.regs = {r.name: r for r in layout()[0]}
        self.rom = bytearray(self.regs["file_9d_data"].end)
        (self.out / "entries.tsv").write_text(
            "scope\tentry\tclass\tevidence\tbytes\tshared_bytes\tranges\topen_edges\n")
        (self.out / "switches.tsv").write_text("scope\ttable\tcount\n")

    def put(self, bank, pc, *words):
        reg = self.regs[bank]
        struct.pack_into(f">{len(words)}I", self.rom, reg.start + pc - reg.vma, *words)

    def root(self, bank, pc, size, tag="", unresolved=0):
        group = "direct_or_documented" if tag else "after_return"
        with (self.out / "entries.tsv").open("a") as f:
            f.write(f"{bank}\t{pc:08X}\t{group}\t{tag}\t{size}\t0\t"
                    f"{pc:08X}-{pc+size:08X}\t{unresolved}\n")

    def candidate(self, bank, pc, *prefix):
        body = (*prefix, 0x24020001, JR_RA, 0)
        self.put(bank, pc - 8, JR_RA, 0, *body)
        self.root(bank, pc, len(body) * 4)
        return dict(scope=bank, entry=f"{pc:08X}", bytes=str(len(body) * 4))

    def test_closed_gap_and_external_call_from_overlay(self):
        pc = 0x80020040
        row = self.candidate("global", pc)
        self.root("global", pc - 16, 16, "call")
        self.root("global", pc + 12, 16, "match")
        self.put("overlay_fire", BASE, 0x0C000000 | ((pc >> 2) & 0x3FFFFFF))
        result, = held.report(self.rom, [row])
        self.assertEqual(result["end"], "8002004C")
        self.assertEqual(result["incoming"], f"overlay_fire/{BASE:08X}/call")
        self.assertEqual(result["closed_predecessor"], 1)
        self.assertEqual(result["successor_anchor"], 1)
        self.assertEqual(result["hold_reason"], "manual-review")

    def test_external_transfer_to_slot_vetoes_even_with_both_anchors(self):
        bank, pc = "overlay_earth", BASE + 64
        row = self.candidate(bank, pc, 0x10000001)  # internal branch to pc + 8
        self.root(bank, pc - 16, 16, "call")
        self.root(bank, pc + 16, 16, "match")
        self.put(bank, BASE, 0x10000012)  # branch from BASE to pc + 12
        result, = held.report(self.rom, [row])
        self.assertEqual(result["interior_transfers"], f"{bank}/{BASE:08X}/branch->{pc+12:08X}")
        self.assertEqual(result["hold_reason"], "interior-transfer")

    def test_alias_cannot_supply_an_anchor_or_veto(self):
        pc = BASE + 64
        row = self.candidate("overlay_earth", pc)
        self.root("overlay_fire", pc - 16, 16, "call")
        self.root("overlay_fire", pc + 4, 8, "match")
        self.root("overlay_fire", pc + 12, 16, "match")
        self.put("overlay_fire", BASE, 0x10000011)
        self.root("overlay_earth", pc - 16, 16, "call", unresolved=1)
        self.root("overlay_earth", pc + 12, 16)
        result, = held.report(self.rom, [row])
        self.assertEqual(result["interior_transfers"], "-")
        self.assertEqual(result["interior_roots"], "-")
        self.assertEqual(result["successor_root"], "after_return")
        self.assertEqual(result["hold_reason"], "no-entry-lead,no-successor-anchor")

    def test_only_candidate_calls_successor(self):
        bank, pc = "overlay_earth", BASE + 64
        row = self.candidate(bank, pc, 0x0C000000 | (((pc + 16) >> 2) & 0x3FFFFFF))
        self.root(bank, pc - 16, 16, "call")
        self.root(bank, pc + 16, 16, "call")
        result, = held.report(self.rom, [row])
        self.assertEqual(result["successor_root"], "call")
        self.assertEqual(result["successor_incoming"], "-")
        self.assertEqual(result["hold_reason"], "no-successor-anchor")

    def test_switch_slot_excluded_and_interior_root_retained(self):
        pc = 0x80020040
        row = self.candidate("global", pc)
        self.root("global", pc + 4, 8, "call")
        self.put("global", DELTA + 0x9B140, pc, pc)
        with (self.out / "switches.tsv").open("a") as f:
            f.write(f"global\t{DELTA + 0x9B140:08X}\t1\n")
        result, = held.report(self.rom, [row])
        self.assertEqual(result["pointer_rom"], "9B144")
        self.assertEqual(result["interior_roots"], "80020044/call")
        self.assertEqual(result["hold_reason"], "interior-root,no-successor-anchor")

    def test_cli_only_reports_the_three_holds(self):
        output = io.StringIO()
        with patch("sys.argv", ["held_boundaries.py", "synthetic"]), \
                patch.object(held, "read_rom", return_value=self.rom), patch("sys.stdout", output):
            held.main()
        data = list(csv.DictReader(io.StringIO(output.getvalue()), delimiter="\t"))
        self.assertEqual([(r["scope"], r["entry"], r["end"]) for r in data],
                         [("global", "80026B70", "80026BC8"), ("global", "8003A2E4", "8003A2F0"),
                          ("global", "8005D9EC", "8005DA5C")])
        self.assertTrue(all("census-range-mismatch" in r["hold_reason"] for r in data))
