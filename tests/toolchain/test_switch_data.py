"""Synthetic GCC and data-flow fixtures. No game or prebuilt objects needed."""
from dataclasses import replace
from pathlib import Path
import struct
import tempfile
import unittest
from unittest.mock import patch

import native
import workpkg
from census import JR_RA
from divergence import analyze
from layout import digest
from switch_data import Table, catalog, for_row, section, verify
from switch_scan import frame_gaps
from matching.test_unlinked_rodata import PC, SOURCE, TARGETS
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

    def test_package_rejects_identical_text_with_reordered_slots(self):
        name = "stage_save_menu_run"
        row, = [r for r in native.records() if r["name"] == name]
        hashes = dict(reversed(line.split()) for line in Path("config/matches.sha256").read_text().splitlines())
        info = dict(row, key="global_800798A8", sha256=hashes["global/" + name], callees=[], data=[])
        source = Path("src/n64/resident/ui/menu_dispatch.c")
        out = Path(self.enterContext(tempfile.TemporaryDirectory()))
        wrong = out / "reversed.c"
        wrong.write_text(source.read_text().replace("case 0:", "case 42:")
                         .replace("case 1:", "case 0:").replace("case 42:", "case 1:"))
        for profile in ("gcc2", "gcc2 -g"):
            with self.subTest(profile=profile):
                code, error = workpkg.build_trial(info, source, name, profile)
                self.assertIsNone(error)
                self.assertEqual(digest(code), info["sha256"])
                code, error = workpkg.build_trial(info, wrong, name, profile)
                self.assertIsNone(code)
                self.assertIn("ordered switch targets differ", error)

    def test_two_vectors_across_low_word_wrap(self):
        out = Path(self.enterContext(tempfile.TemporaryDirectory()))
        self.enterContext(patch.object(native, "OUT", out))
        src = out / "two.c"
        src.write_text("""unsigned multi(unsigned a, unsigned b, unsigned x){
    switch (a) {
    case 0: x += 9; break;
    case 1: x -= 8; break;
    case 2: x ^= 5; break;
    case 3: x += 17; break;
    case 4: x >>= 1; break;
    case 5: x <<= 1; break;
    }
    switch (b) {
    case 0: return x + 7;
    case 1: return x >> 2;
    case 2: return 3 * x;
    case 3: return -x;
    case 4: return x - 19;
    case 5: return x + 13;
    default: return 0;
    }
}
""")
        offsets = ((32, 40, 48, 56, 64, 72), (108, 116, 124, 136, 144, 152))
        vectors = [struct.pack(">6I", *(PC + k for k in group)) for group in offsets]
        tables = (Table("global", PC + 0x18, 0x8011FFF0, 6, digest(vectors[0])),
                  Table("global", PC + 0x64, 0x80120008, 6, digest(vectors[1])))
        body = dict(native.compile_unit("trial", "-O2", src, tables=tables))["multi"]
        code = native.link("multi", body, PC, "", "-O2", tables=tables)
        self.assertEqual(verify(out / "multi", PC, code, tables), list(zip(tables, vectors)))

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
