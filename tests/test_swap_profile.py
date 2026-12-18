"""Assemble one synthetic GCC caller with and without GNU as branch swapping."""
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

import native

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

    def test_profile_validation(self):
        with self.assertRaisesRegex(ValueError, "one GCC function"):
            native.records()  # swap_probe has no manifest row
        for lines in ([], ["name"], ["unit", "a", "a"], ["unit", "facing"], ["unit", "a/b"]):
            with self.subTest(lines=lines), self.assertRaises(ValueError):
                native.swap_units(lines)
