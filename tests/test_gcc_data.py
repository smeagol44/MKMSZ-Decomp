"""Synthetic scalar conversion fixture for the pinned GCC and gas."""
from dataclasses import replace
from pathlib import Path
import struct
import tempfile
import unittest
from unittest.mock import patch

from elftools.elf.elffile import ELFFile

import gcc_data
import native
from layout import digest


class DoubleTests(unittest.TestCase):
    def setUp(self):
        out = Path(self.enterContext(tempfile.TemporaryDirectory()))
        self.enterContext(patch.object(native, "OUT", out))
        self.stem = out / "probe"
        self.src = out / "unsigned.c"
        self.src.write_text("double probe(unsigned x) { return x; }\n")
        self.pc = 0x80014000
        self.data = struct.pack(">d", 2**32)
        self.spec = gcc_data.Double("global", self.pc + 24, 0x800AD790, digest(self.data))
        self.specs = (self.spec,)
        body = dict(native.compile_unit("trial", "-O2", self.src, tables=self.specs))["probe"]
        self.code = native.link("probe", body, self.pc, "", "-O2", tables=self.specs)

    def test_double_and_package(self):
        import workpkg
        self.assertEqual(gcc_data.verify(self.stem, self.pc, self.code, self.specs), [(self.spec, self.data)])
        info = dict(scope="global", start=f"{self.pc:X}", end=f"{self.pc+len(self.code):X}",
                    key="unsigned", sha256=digest(self.code), callees=[], data=[])
        with patch.object(gcc_data, "doubles", return_value=self.specs):
            self.assertEqual(workpkg.build_trial(info, self.src, "probe", "gcc2"), (self.code, None))
        wrong = replace(self.spec, sha256="0" * 64)
        with patch.object(gcc_data, "doubles", return_value=(wrong,)):
            code, error = workpkg.build_trial(info, self.src, "probe", "gcc2")
            self.assertIsNone(code)
            self.assertIn("wrong double literal", error)

    def test_reject_wrong_reference_and_padding(self):
        for bad in (replace(self.spec, site=self.spec.site + 4), replace(self.spec, base=self.spec.base + 8),
                    replace(self.spec, base=self.spec.base + 4)):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                gcc_data.verify(self.stem, self.pc, self.code, (bad,))
        with self.assertRaisesRegex(ValueError, "lui/ldc1"):
            gcc_data.verify(self.stem, self.pc, bytes(len(self.code)), self.specs)
        with self.stem.with_suffix(".elf").open("r+b") as f:
            ro = ELFFile(f).get_section_by_name(".rodata")
            f.seek(ro["sh_offset"] + 8)
            f.write(b"x")
        with self.assertRaisesRegex(ValueError, "padding"):
            gcc_data.verify(self.stem, self.pc, self.code, self.specs)

    def test_catalog_scope(self):
        row = dict(scope="global", start="80071498", end="800714FC")
        literal, = gcc_data.for_row(row)
        self.assertEqual(literal.location()[0], "resident_data_3")
        self.assertEqual(literal.sha256, digest(self.data))
        self.assertFalse(gcc_data.for_row(dict(row, scope="overlay_fire")))
