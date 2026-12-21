"""Synthetic IDO placements. No ROM input or stock instructions."""
import tempfile
import unittest
from io import BytesIO
from pathlib import Path
from unittest.mock import patch

from elftools.elf.elffile import ELFFile

import ido_bss
import native

HEADER = "name\tstart\tlayout"
PROBE = "probe\t800BCD9C\t0:4,4:4"
PC = 0x80003000
SOURCE = """int probe(int n)
{
    static int a, b;
    a = b;
    b = n;
    return a;
}
"""


class IdoBssTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.src = self.root / "probe.c"
        self.src.write_text(SOURCE)
        out = patch.object(native, "OUT", self.root)
        out.start()
        self.addCleanup(out.stop)

    def link(self, *lines, **kwargs):
        with patch.dict(native.IDO_BSS, ido_bss.parse([HEADER, *lines]), clear=True):
            return native.link("probe", self.src, PC, "", "-O2", **kwargs)

    def test_bad_metadata(self):
        for bad in ["", "probe\t0x800BCD9C\t0:4", "a\t800BCD98\t0:4,4:4",
                    "a\t800BCD9E\t0:4", "a\t800BC000\t0:4,0:4",
                    "a\t800BC000\t4:4", "a\t800BC000\t0:8",
                    "a\t800B43BC\t0:4", "a\t802ECE30\t0:4", PROBE]:
            with self.subTest(line=bad), self.assertRaises(ValueError):
                ido_bss.parse([HEADER, PROBE, bad])
        ido_bss.parse([HEADER, PROBE, "adjacent\t800BCDA4\t0:4"])

    def test_alignment_prefix_is_unowned_and_inaccessible(self):
        previous = "earlier\t800BCD9C\t0:2,2:1"
        placed = "probe\t800BCD9C\tpad3,3:1,4:1,8:4"
        self.src.write_text("""int probe(int n)
{
    static unsigned char prefix[3], a, b;
    static int total;
    a = n;
    b = n + 1;
    total += a + b;
    return total;
}
""")
        code = self.link(previous, placed)
        immediates = {code[k+2:k+4].hex() for k in range(0, len(code), 4)}
        self.assertTrue({"cd9f", "cda0", "cda4"} <= immediates)
        for bad in ("pad3", "pad4,4:1", "pad2,3:1", "pad2,2:2,4:1", "pad3,4:4"):
            with self.subTest(layout=bad), self.assertRaises(ValueError):
                ido_bss.parse([HEADER, previous, "probe\t800BCD9C\t" + bad])
        self.src.write_text(self.src.read_text().replace("a = n;", "prefix[0] = n; a = n;"))
        with self.assertRaisesRegex(ValueError, "unexpected BSS access"):
            self.link(previous, placed)

    def test_eligibility(self):
        specs = ido_bss.parse([HEADER, PROBE])
        good = dict(name="probe", unit="u", compiler="ido", scope="global", status="match")
        ido_bss.validate_manifest(specs, [good])
        for rows in [[], [good, dict(good, name="other")], [dict(good, compiler="gcc")],
                     [dict(good, scope="overlay_water")], [dict(good, status="nonmatch")]]:
            with self.subTest(rows=rows), self.assertRaises(ValueError):
                ido_bss.validate_manifest(specs, rows)
        with patch.dict(native.IDO_BSS, specs), self.assertRaises(ValueError):
            native.link("probe", "", PC, "", "-O2")
        with self.assertRaises(ValueError):
            self.link(PROBE, group=[good])

    def test_wrong_offsets_and_data(self):
        for suffix in ["0:4", "0:4,4:2", "0:4,8:4", "0:4,4:4,8:4", "0:4,4:4,10:4"]:
            with self.subTest(layout=suffix), self.assertRaises(ValueError):
                self.link("probe\t800BCD9C\t" + suffix)
        with self.assertRaisesRegex(ValueError, "unplaced"):
            self.link()
        for declaration in ["int public;", "int initialized = 42;"]:
            self.src.write_text(declaration + "\n" + SOURCE)
            with self.subTest(declaration=declaration), self.assertRaises(ValueError):
                self.link(PROBE)

    def test_explicit_static_address(self):
        self.src.write_text("""extern void send(int, int, short *);
int probe(int n)
{
    static int word;
    static short cfg;
    word = n;
    if (n < 0)
        cfg = 0;
    else
        cfg = n;
    send(1, 2, &cfg);
    return word;
}
""")
        base = "probe\t800BCD9C\t0:4,4:2"
        line = base + ",addr=4"
        blocks = ido_bss.parse([HEADER, line])
        with patch.dict(native.IDO_BSS, blocks, clear=True):
            code = native.link("probe", self.src, PC, "send = 0x80001000;\n", "-O2")
        self.assertIn(bytes.fromhex("24c6cda0"), code)
        # A normal width check is still mandatory even at the declared address.
        for bad in [base, base + ",addr=0", base + ",addr=2", base + ",addr=4,addr=4",
                    PROBE + ",addr=4"]:
            with self.subTest(layout=bad), self.assertRaises(ValueError):
                self.link(bad)
        self.src.write_text(SOURCE)
        with self.assertRaisesRegex(ValueError, "missing BSS address"):
            self.link(PROBE + ",addr=4")

    def test_relocated_words(self):
        code = self.link(PROBE)
        elf = ELFFile(BytesIO((self.root / "probe.elf").read_bytes()))
        self.assertEqual(elf.get_section_by_name(".bss")["sh_type"], "SHT_NOBITS")
        self.assertEqual(elf.get_section_by_name(".bss")["sh_addr"], 0x800BCD9C)
        immediates = {code[k+2:k+4].hex() for k in range(0, len(code), 4)}
        self.assertTrue({"800c", "cd9c", "cda0"} <= immediates)
        block = ido_bss.parse([HEADER, PROBE])["probe"]
        obj = ELFFile(BytesIO((self.root / "probe.o").read_bytes()))
        refs = ido_bss.references(obj, block, "probe")
        refs[min(refs)] ^= 4
        with self.assertRaisesRegex(ValueError, "misplaced"):
            ido_bss.verify(elf, block, refs)
        wrong = "probe\t800BCD98\t0:4,4:4"
        self.assertNotEqual(self.link(wrong), code)
        with self.assertRaisesRegex(ValueError, "section"):
            ido_bss.verify(elf, ido_bss.parse([HEADER, wrong])["probe"], refs)
