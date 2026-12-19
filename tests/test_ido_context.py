"""Compile synthetic IDO caller/callee pairs. No ROM or archive required."""

from contextlib import chdir
import os
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import ido_bss
from layout import digest
import native


class IdoContextTest(unittest.TestCase):
    def setUp(self):
        self.rows = [
            dict(name=name, compiler="ido", unit=name, scope="global", status="match",
                 start=start, end=end)
            for name, start, end in [("caller", "80003000", "80003080"),
                                      ("helper", "80001000", "80001008")]
        ]
        blocks = ido_bss.parse(["name\tstart\tlayout", "caller\t800BC000\t0:4,with=helper"])
        self.enterContext(patch.dict(native.IDO_BSS, blocks, clear=True))
        self.enterContext(patch("native.records", return_value=self.rows))
        root = Path(self.enterContext(tempfile.TemporaryDirectory()))
        self.enterContext(patch.object(native, "OUT", root))
        cc = Path(os.getenv("IDO", ".toolchain/ido/cc")).resolve()
        self.enterContext(patch.dict(os.environ, IDO=str(cc)))
        self.enterContext(chdir(root))
        Path("src").mkdir()
        Path("config").mkdir()
        Path("config/symbols.ld").touch()
        self.caller = Path("src/caller.c")
        self.helper = Path("src/helper.c")
        self.helper.write_text("int helper(int x) { return x + 3; }\n")
        self.caller.write_text("""extern int helper(int);
int caller(int n)
{
    static int last;
    last = helper(n);
    return last;
}
""")
        code = native.link("helper", self.helper, 0x80001000, "", "-O2")
        self.assertEqual(len(code), 8)
        Path("config/matches.sha256").write_text(f"{digest(code)} global/helper\n")

    def compile(self):
        (row, code), = native.compile_all(only={"caller"})
        self.assertEqual(row, self.rows[0])
        return code

    def test_preserves_standalone_target(self):
        caller = self.compile()
        self.assertIn((0x0C000400).to_bytes(4, "big"), caller)
        self.assertNotIn((0x0C000C00 + len(caller) // 4).to_bytes(4, "big"), caller)
        with self.assertRaisesRegex(ValueError, "callee address"):
            native.link("caller", self.caller, 0x80003000, "helper = 0x80001004;\n",
                        "-O2", peer=self.rows[1])

    def test_rejects_wrong_context(self):
        for replacement, reason in [
            ("int helper(int x) { return x + 4; }", "bytes changed"),
            ("int helper(int x) { return x + 3; } int extra(void) { return 0; }", "symbols"),
        ]:
            self.helper.write_text(replacement + "\n")
            with self.subTest(reason=reason), self.assertRaisesRegex(ValueError, reason):
                self.compile()

    def test_rejects_metadata(self):
        for suffix in ("with=", "with=caller", "with=x,with=y"):
            with self.assertRaises(ValueError):
                ido_bss.parse(["name\tstart\tlayout", "caller\t800BC000\t0:4," + suffix])
        for bad in [dict(status="nonmatch"), dict(scope="overlay_fire"), dict(compiler="gcc")]:
            with self.assertRaises(ValueError):
                ido_bss.validate_manifest(native.IDO_BSS, [self.rows[0], dict(self.rows[1], **bad)])
        self.rows[1]["end"] = "8000100C"
        with self.assertRaisesRegex(ValueError, "extent"):
            self.compile()
