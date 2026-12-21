"""Synthetic ABI disagreements, header use, host widths and machine constraints."""

import json
from pathlib import Path
import tempfile
import unittest

from portability import profile
from source_audit import audit, new_signatures


class QualityTests(unittest.TestCase):
    def test_alias_resolution_scope_and_review(self):
        with tempfile.TemporaryDirectory() as temp:
            a, b = [Path(temp) / f"{stem}.c" for stem in ("fire", "water")]
            manifest = [dict(scope="overlay_" + f.stem, unit=f.stem, name="step", compiler="gcc")
                        for f in (a, b)]
            a.write_text("typedef int Word; extern void call(Word); extern void call(int);"
                         "void step(void) { call(1); }")
            b.write_text("int step(void *p) { return p != 0; }")
            original = audit([a, b], manifest)
            self.assertFalse(original["signature_review"])
            a.write_text(a.read_text() + "extern void call(unsigned char *);")
            changed = audit([a, b], manifest)
            self.assertEqual(new_signatures(original, changed),
                             {"overlay_fire/call": ["void(ptr)", "void(s32)"]})
            self.assertFalse(new_signatures(changed, original))
            self.assertFalse(new_signatures(changed, json.loads(json.dumps(changed))))

    def test_signature_migration_keeps_shape_and_bank(self):
        migration = [dict(scope="overlay_fire", previous="func_802ECE30", name="fire_init")]
        prior = {"signature_review": {"overlay_fire/func_802ECE30": {"void(ptr)": []}}}
        current = {"signature_review": {"overlay_fire/fire_init": {"void(ptr)": [], "int(ptr)": []},
                                        "overlay_wind/fire_init": {"void(ptr)": []}}}
        self.assertEqual(new_signatures(prior, current, changes=migration),
                         {"overlay_fire/fire_init": ["int(ptr)"], "overlay_wind/fire_init": ["void(ptr)"]})
        prior["signature_review"]["overlay_fire/fire_init"] = {}
        with self.assertRaises(ValueError):
            new_signatures(prior, current, changes=migration)

    def test_shift_literal_and_bitfield(self):
        with tempfile.TemporaryDirectory() as temp:
            p = Path(temp) / "bits.c"
            p.write_text("struct S { unsigned mode:4; }; unsigned choose(unsigned n) {"
                         "return (1u << n) | (1u << 3) | 0x80000004u; }")
            result = audit([p], [dict(scope="global", unit="bits", name="choose", compiler="gcc")])
            self.assertEqual({k: len(v) for k, v in result["locations"].items()},
                             {"bitfield": 1, "nonliteral_shift": 1, "kseg_literal_candidate": 1})

    def test_width_diagnostic(self):
        with tempfile.TemporaryDirectory() as temp:
            p = Path(temp) / "layout.c"
            p.write_text("typedef char check[sizeof(void *) == 4 ? 1 : -1];"
                         "unsigned address(void *p) { return (unsigned)p; }")
            self.assertFalse(profile("gcc", 32, [p])["rejected"])
            wide = profile("gcc", 64, [p])
            self.assertEqual(wide["rejected"], [str(p)])
            self.assertEqual(wide["per_location"]["-Wpointer-to-int-cast"], 1)
