"""Exercise the IDO assembler's VR4300 multiply hazard option on a synthetic function."""
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import native


class IdoMulTest(unittest.TestCase):
    def test_only_listed_ido_function_changes(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory()))
        self.enterContext(patch.object(native, "OUT", root))
        source = root / "squares.c"
        source.write_text("float squares(float a, float b) { return a*a + b*b; }\n")

        def build():
            return native.link("squares", source, 0x80001000, "", "-O2")

        plain = build()
        self.assertEqual(len(plain), 16)
        with patch.object(native, "IDO_MUL", native.ido_mul_names(["name", "squares"])):
            self.assertEqual(build(), plain[:4] + bytes(4) + plain[4:])
            with self.assertRaisesRegex(ValueError, "standalone IDO"):
                native.link("squares", "assembly", 0x80001000, "", "-O2")
            with self.assertRaisesRegex(ValueError, "inconsistent IDO"):
                native.link("squares", source, 0x80001000, "", "-O2", peer={"name": "other"})
            with self.assertRaises(ValueError):
                native.records()  # synthetic name is absent
        self.assertEqual(build(), plain)

    def test_bad_profile(self):
        for lines in ([], ["unit"], ["name", "x", "x"], ["name", "x/y"], ["name", ""]):
            with self.subTest(lines=lines), self.assertRaises(ValueError):
                native.ido_mul_names(lines)
