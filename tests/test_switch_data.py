"""Synthetic GCC and data-flow fixtures. No game or prebuilt objects needed."""
from dataclasses import replace
from pathlib import Path
import struct
import tempfile
import unittest
from unittest.mock import patch

import native
from census import JR_RA
from divergence import analyze
from layout import digest
from switch_data import Table, catalog, for_row, section, verify
from switch_scan import frame_gaps
from test_unlinked_rodata import PC, SOURCE, TARGETS
from unlinked_defs import reaching_writes


class PlacementTests(unittest.TestCase):
    def test_scoped_location(self):
        water, = for_row(dict(scope="overlay_water", start="802EE624", end="802EE920"))
        self.assertEqual(water.location()[0], "file_a1_data")
        self.assertFalse(for_row(dict(scope="overlay_bridge", start="802EE624", end="802EE920")))
        with self.assertRaises(ValueError):
            replace(water, base=water.site).location()
        with self.assertRaises(ValueError):
            section((water, replace(water, base=water.base + water.size + 4)))
        self.assertEqual(len(set(t.location() for t in catalog())), len(catalog()))

    def test_placed_gcc_switch(self):
        out = Path(self.enterContext(tempfile.TemporaryDirectory()))
        self.enterContext(patch.object(native, "OUT", out))
        src = out / "test.c"
        src.write_text(SOURCE)
        data = struct.pack(">8I", *TARGETS)
        t = Table("global", PC + 24, 0x8011F004, 8, digest(data))
        body = dict(native.compile_unit("trial", "-O2", src, tables=(t,)))["probe"]
        code = native.link("probe", body, PC, "", "-O2", tables=(t,))
        self.assertEqual(verify(out / "probe", PC, code, (t,)), [(t, data)])
        for bad in (replace(t, sha256="0" * 64), replace(t, base=t.base + 4),
                    replace(t, site=t.site + 4), replace(t, count=7)):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                verify(out / "probe", PC, code, (bad,))
        src.write_text(SOURCE + "\nint extra = 1;\n")
        with self.assertRaises(ValueError):
            dict(native.compile_unit("trial", "-O2", src, tables=(t,)))

    def test_case_edges_apply_slot_before_join(self):
        # jr t0, write s0 in slot. One arm rewrites s0, both consume s1.
        body = struct.pack(">6I", 0x01000008, 0x24100001, 0x24100002,
                           0x02201021, JR_RA, 0)
        cases = {0: (8, 12, 8)}
        blocks = analyze(body, 0, cases=cases)["blocks"]
        self.assertIn("s1", blocks[0]["live_in"])
        self.assertEqual(reaching_writes(body, 0, 12, "s0", cases=cases),
                         dict(status="all-written", writes=[4, 8]))
        for invalid in ({0: [24]}, {4: [8]}, {0: []}, {}):
            self.assertEqual(reaching_writes(body, 0, 12, "s0", cases=invalid)["status"], "unknown")

    def test_frame_holes(self):
        # Outgoing word at 20, saved register at 56, next word at 60.
        words = [0x27BDFFB8, 0xAFA40014, 0xAFB00038, 0xAFBF003C]
        report = analyze(struct.pack(">4I", *words), 0)
        self.assertEqual(frame_gaps(report), [(24, 56), (64, 72)])
        self.assertIsNone(frame_gaps(analyze(struct.pack(">5I", *words, 0x27A40018), 0)))
