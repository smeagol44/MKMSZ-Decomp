"""Assemble one synthetic GCC caller with and without GNU as branch swapping."""
from dataclasses import replace
import re
import struct
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

import native
from layout import digest
from switch_data import Table, verify
from matching.test_unlinked_rodata import SOURCE as SWITCH

SOURCE = """extern int consumer(int);
int probe(int value) { return consumer(value); }
"""
PREFIX = bytes.fromhex("27bdffe8 afbf0010 0c0048d1 00000000 8fbf0010")
PLAIN = PREFIX + bytes.fromhex("27bd0018 03e00008 00000000")
SWAPPED = PREFIX + bytes.fromhex("03e00008 27bd0018")


class SwapProfileTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.src = Path(tmp.name) / "probe.c"
        self.src.write_text(SOURCE)
        for name, value in (("OUT", self.src.parent), ("SWAP_UNITS", {"swap_probe"})):
            ctx = patch.object(native, name, value)
            ctx.start()
            self.addCleanup(ctx.stop)

    def compile(self, unit, **kwargs):
        body = dict(native.compile_unit(unit, "-O2", self.src, **kwargs))["probe"]
        return native.link("probe", body, 0x80001004, "consumer = 0x80012344;\n", "-O2")

    def test_only_assembler_option_changes(self):
        self.assertEqual(self.compile("plain_probe"), PLAIN)
        assembly = (native.OUT / "probe.s").read_text()
        self.assertEqual(self.compile("swap_probe"), SWAPPED)
        self.assertEqual((native.OUT / "probe.s").read_text(), assembly)
        self.assertEqual(self.compile("plain_probe"), PLAIN)

    def test_isolated_text_only(self):
        with self.assertRaisesRegex(ValueError, "non-debug text"):
            self.compile("swap_probe", unit_flags=["-g"])
        with self.assertRaisesRegex(ValueError, "non-debug text"):
            self.compile("swap_probe", tables=(object(),))
        self.src.write_text("int data = 12;\n" + SOURCE)
        with self.assertRaisesRegex(ValueError, "data placement"):
            self.compile("swap_probe")
        self.src.write_text(SOURCE + "int other(int x) { return x + 1; }\n")
        with self.assertRaisesRegex(ValueError, "one GCC function"):
            self.compile("swap_probe")

    def test_one_switch_with_local_relocations(self):
        pc = 0x80001004
        slots = struct.pack(">8I", *(pc + n for n in (32, 44, 52, 32, 60, 68, 76, 84)))
        spec = Table("global", pc + 24, 0x800A9FB8, 8, digest(slots))
        self.src.write_text(SWITCH)

        def compile_switch(tables=(spec,)):
            return dict(native.compile_unit("swap_probe", "-O2", self.src, tables=tables))["probe"]

        body = compile_switch()
        self.assertIsInstance(body, native.SwapAssembly)
        code = native.link("probe", body, pc, "", "-O2", tables=(spec,))
        stem = native.OUT / "probe"
        self.assertEqual(verify(stem, pc, code, (spec,)), [(spec, slots)])
        wrong = replace(spec, sha256=digest(slots[::-1]))
        with self.assertRaisesRegex(ValueError, "ordered switch targets"):
            verify(stem, pc, code, (wrong,))
        for tables in ((), (wrong,)):
            with self.subTest(tables=tables), self.assertRaisesRegex(ValueError, "own data"):
                native.link("probe", body, pc, "", "-O2", tables=tables)
        literal = re.sub(r"\.word\s+\.L\d+", f".word 0x{pc + 32:X}", body.text, count=1)
        self.assertNotEqual(literal, body.text)
        with self.assertRaisesRegex(ValueError, "switch object"):
            native.link("probe", replace(body, text=literal), pc, "", "-O2", tables=(spec,))
        for tables in ((spec, spec), (replace(spec, base=pc),)):
            with self.subTest(tables=tables), self.assertRaises(ValueError):
                compile_switch(tables)
        for source in (SOURCE, SWITCH + "int extra = 1;", SWITCH + "void extra(void) {}"):
            self.src.write_text(source)
            with self.subTest(source=source), self.assertRaises(ValueError):
                compile_switch()

    def test_profile_validation(self):
        with self.assertRaisesRegex(ValueError, "one GCC function"):
            native.records()  # swap_probe has no manifest row
        for lines in ([], ["name"], ["unit", "a", "a"], ["unit", "actor_face_opponent"], ["unit", "a/b"]):
            with self.subTest(lines=lines), self.assertRaises(ValueError):
                native.swap_units(lines)
