"""Operation Delta II: .data label-vector placement. Synthetic, media-free.

Positive and negative fixtures for the catalog, the location rule, the
object and relocation checks, exact-link verification, the dispatch decoder
and the build's data-ownership check. No ROM or game data is needed: vector
addresses are real layout addresses, but every word is compiled here.
"""
from dataclasses import replace
from io import BytesIO
from pathlib import Path
import struct
import tempfile
import unittest
from unittest.mock import patch

from elftools.elf.elffile import ELFFile

import build
import gcc_data
import label_vectors
import native
from label_vectors import LabelVector, PlacementError, dispatch, parse
from layout import digest

PC = 0x80028F3C          # a global text address; the code itself is synthetic
BASE = 0x800A0000        # inside resident .data, clear of reserved intervals
GOTO = """extern unsigned short sel;
extern void f(int);
void probe(void)
{
    static void *actions[] = { &&a0, &&a1, &&a2, &&a3, &&a4 };
    unsigned short s = sel;
    sel = 0;
    goto *actions[s];
a0: f(0); return;
a1: f(1); return;
a2: f(2); return;
a3: f(3); return;
a4: f(4);
}
"""
SYMBOLS = "sel = 0x800EEC20;\nf = 0x8002B08C;\n"


def jr_sites(code, addr):
    return [addr + 4 * i for i, (w,) in enumerate(struct.iter_unpack(">I", code))
            if w >> 26 == 0 and w & 0x3F == 8 and w != 0x03E00008]


class Fixture(unittest.TestCase):
    def setUp(self):
        self.out = Path(self.enterContext(tempfile.TemporaryDirectory()))
        self.enterContext(patch.object(native, "OUT", self.out))

    def place(self, source=GOTO, count=5, unit_flags=None, name="probe", unit="trial"):
        """Compile and link at PC/BASE; return (vector, code, data words)."""
        src = self.out / f"{unit}.c"
        src.write_text(source)
        draft = LabelVector("global", PC, PC + 4, PC, BASE, count, "0" * 64)
        body = dict(native.compile_unit(unit, "-O2", src, tables=(draft,), unit_flags=unit_flags))[name]
        code = native.link(name, body, PC, SYMBOLS, "-O2", tables=(draft,))
        site, = jr_sites(code, PC)
        image = ELFFile(BytesIO((self.out / f"{name}.elf").read_bytes()))
        data = image.get_section_by_name(".data").data()[:4 * count]
        return LabelVector("global", PC, PC + len(code), site, BASE, count, digest(data)), code, data


class PlacedVectorTests(Fixture):
    def test_exact_link_verifies(self):
        v, code, data = self.place()
        self.assertEqual(label_vectors.verify(self.out / "probe", PC, code, (v,)), [(v, data)])
        targets = struct.unpack(">5I", data)
        self.assertTrue(all(PC <= t < PC + len(code) for t in targets))
        self.assertEqual(len(set(targets)), 5)
        found = dispatch({PC + 4 * i: w for i, (w,) in enumerate(struct.iter_unpack(">I", code))}, v.site)
        self.assertEqual(found, (BASE, False))

    def test_verify_rejects_wrong_catalog_values(self):
        v, code, _ = self.place()
        for bad in (replace(v, sha256="0" * 64), replace(v, base=v.base + 4),
                    replace(v, site=v.site + 4), replace(v, count=4),
                    replace(v, start=v.start + 4), replace(v, end=v.end + 4)):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                label_vectors.verify(self.out / "probe", PC, code, (bad,))

    def test_gcc_data_routes_label_vectors(self):
        v, code, data = self.place()
        self.assertTrue(gcc_data.is_label((v,)))
        self.assertIn(".data 0x800A0000", gcc_data.section((v,)))
        self.assertEqual(gcc_data.verify(self.out / "probe", PC, code, (v,)), [(v, data)])

    def test_debug_profile_accepts_label_vector(self):
        v, code, data = self.place(unit_flags=("-g",))
        self.assertEqual(label_vectors.verify(self.out / "probe", PC, code, (v,)), [(v, data)])

    def test_swap_profile_accepts_label_vector(self):
        with patch.object(native, "SWAP_UNITS", frozenset({"swaptrial"})):
            v, code, data = self.place(unit="swaptrial")
        self.assertEqual(label_vectors.verify(self.out / "probe", PC, code, (v,)), [(v, data)])


class RejectedObjectTests(Fixture):
    def rejects(self, source, message):
        with self.assertRaisesRegex(ValueError, message):
            v, code, _ = self.place(source)
            label_vectors.verify(self.out / "probe", PC, code, (v,))

    def test_extra_data_object(self):
        # A second global is a second symbol; a static local shares .data.
        self.rejects(GOTO + "int extra = 1;\n", "only data is label vectors")
        self.rejects(GOTO.replace("unsigned short s = sel;",
                                  "static int extra = 7; unsigned short s = sel + extra;"),
                     "unexpected .data line")

    def test_external_slot(self):
        self.rejects(GOTO.replace("&&a4", "(void *)f"), "unexpected .data line")

    def test_own_function_address_is_not_a_label(self):
        self.rejects(GOTO.replace("&&a4", "(void *)probe"), "unexpected .data line")

    def test_trailing_zero_words_are_not_padding(self):
        # gas pads .data to 16 bytes; real zero words must not pass as padding.
        self.rejects(GOTO.replace("&&a4 }", "&&a4, 0 }"), "unexpected .data line")
        self.rejects(GOTO.replace("&&a4 }", "&&a4, 0, 0, 0 }"), "unexpected .data line")

    def test_wrong_slot_count(self):
        with self.assertRaisesRegex(label_vectors.VectorObjectError, "expected 6 label slots, got 5"):
            self.place(count=6)

    def test_biased_index(self):
        self.rejects(GOTO.replace("goto *actions[s];", "goto *actions[s - 1];"),
                     "names no vector|no dispatch")

    def test_const_vector_is_not_the_data_form(self):
        self.rejects(GOTO.replace("static void *actions", "static void *const actions"),
                     "only data is label vectors")

    def test_switch_is_not_a_label_vector(self):
        switch = GOTO.replace("static void *actions[] = { &&a0, &&a1, &&a2, &&a3, &&a4 };\n", "") \
            .replace("goto *actions[s];", "switch (s) { case 0: goto a0; case 1: goto a1; "
                     "case 2: goto a2; case 3: goto a3; case 4: goto a4; }")
        self.rejects(switch, "only data is label vectors|missing label vector")

    def test_bss_beside_vector(self):
        self.rejects(GOTO.replace("unsigned short s = sel;", "static int seen; unsigned short s = sel; seen++;"),
                     "only data is label vectors|unexpected allocated|common symbol")

    def test_two_functions(self):
        self.rejects(GOTO + "void other(void) { f(9); }\n", "only data is label vectors")

    def test_unit_without_vector(self):
        with self.assertRaisesRegex(ValueError, "missing label vector"):
            self.place("extern void f(int);\nvoid probe(void) { f(1); }\n")


class LocationTests(unittest.TestCase):
    def vector(self, **kw):
        return replace(LabelVector("global", 0x80028F3C, 0x8002B05C, 0x80028FA4, BASE, 25, "0" * 64), **kw)

    def test_resident_data_only(self):
        self.assertEqual(self.vector().location(), ("resident_data_1", BASE - 0x8009A540))
        for bad in (dict(base=0x800AD000),        # resident .rodata (switch vectors)
                    dict(base=0x800A4400),        # runs past resident .data
                    dict(base=BASE + 2),          # misaligned
                    dict(count=0), dict(count=513),
                    dict(site=0x8002B05C),        # outside the owner
                    dict(scope="overlay_nowhere")):
            with self.subTest(bad=bad), self.assertRaises(PlacementError):
                self.vector(**bad).location()

    def test_overlay_data_tail_only(self):
        v = self.vector(scope="overlay_water", start=0x802EDC00, end=0x802EE000, site=0x802EDC44)
        with self.assertRaises(PlacementError):          # overlay text
            replace(v, base=0x802EDC80).location()
        self.assertEqual(replace(v, base=0x802F2C00).location()[0], "file_a1_data")

    def test_reserved_and_mutual_overlaps(self):
        validate = label_vectors.validate
        validate((self.vector(),))
        for bad in (dict(base=0x8009FB00),        # selector slots at 8009FB08
                    dict(base=0x8009A540)):       # RSP task descriptor at +8
            with self.subTest(bad=bad), self.assertRaisesRegex(PlacementError, "overlaps"):
                validate((self.vector(**bad),))
        with self.assertRaisesRegex(PlacementError, "overlapping label vectors"):
            validate((self.vector(), self.vector(site=0x80028FA8, base=BASE + 8)))
        with self.assertRaisesRegex(PlacementError, "duplicate"):
            validate((self.vector(), self.vector(base=BASE + 0x100)))
        with self.assertRaisesRegex(PlacementError, "owners"):
            validate((self.vector(), self.vector(start=0x80028F40, site=0x80028FB0, base=BASE + 0x100)))
        validate((self.vector(), self.vector(site=0x80028FB0, base=BASE + 100)))  # same owner, contiguous
        with self.assertRaisesRegex(PlacementError, "contiguous"):
            validate((self.vector(), self.vector(site=0x80028FB0, base=BASE + 104)))

    def test_overlay_switch_overlap(self):
        import switch_data
        t = next(t for t in switch_data.catalog() if t.scope == "overlay_water")
        v = self.vector(scope="overlay_water", start=0x802EDC00, end=0x802EE000, site=0x802EDC48,
                        base=t.base, count=2)
        with self.assertRaisesRegex(PlacementError, "overlaps switch"):
            label_vectors.validate((v,))

    def test_catalog_parsing(self):
        head = "\t".join(label_vectors.HEADER)
        row = "global\t80028F3C\t8002B05C\t80028FA4\t8009FA18\t25\t" + "a" * 64
        self.assertEqual(parse([head, row])[0].base, 0x8009FA18)
        for bad in (["scope\tsite"], [head, row.replace("8009FA18", "8009fa18")],
                    [head, row.replace("\t25\t", "\t+25\t")], [head, row.replace("\t25\t", "\t0\t")],
                    [head, row + "\textra"], [head, row.replace("a" * 64, "z" * 64)]):
            with self.subTest(bad=bad), self.assertRaises(PlacementError):
                parse(bad)

    def test_repository_catalog(self):
        v, = label_vectors.catalog()
        self.assertEqual((v.scope, v.site, v.base, v.count), ("global", 0x80028FA4, 0x8009FA18, 25))
        row = dict(scope="global", start="80028F3C", end="8002B05C")
        self.assertEqual(gcc_data.for_row(row), (v,))
        with self.assertRaisesRegex(PlacementError, "owner extent"):
            gcc_data.for_row(dict(row, end="8002B060"))
        self.assertEqual(gcc_data.for_row(dict(row, start="80000450", end="80000460")), ())
        owner, = (r for r in native.records()
                  if r["scope"] == "global" and r["start"] == "80028F3C")
        self.assertEqual((owner["end"], owner["name"], owner["compiler"], owner["status"]),
                         ("8002B05C", "player_process", "gcc", "match"))
        self.assertEqual(gcc_data.for_row(owner), (v,))


class DispatchDecoderTests(unittest.TestCase):
    # Stock-form indexed load (80028F94..80028FA8 shape, synthetic words).
    STOCK = [0x00041080,  # sll  $2,$4,2
             0x3C01800A,  # lui  $1,0x800A
             0x00220821,  # addu $1,$1,$2
             0x8C22FA18,  # lw   $2,-0x5E8($1)
             0x00400008,  # jr   $2
             0x00000000]

    def words(self, seq, at=0x80001000):
        return {at + 4 * i: w for i, w in enumerate(seq)}

    def test_stock_form(self):
        self.assertEqual(dispatch(self.words(self.STOCK), 0x80001010), (0x8009FA18, False))

    def test_hoisted_form_and_guard(self):
        seq = [0x3C03800A,  # lui   $3,0x800A
               0x2463FA18,  # addiu $3,$3,-0x5E8
               0x2C820019,  # sltiu $2,$4,25
               0x00041080,  # sll   $2,$4,2
               0x00621021,  # addu  $2,$3,$2
               0x8C420000,  # lw    $2,0($2)
               0x00400008]  # jr    $2
        self.assertEqual(dispatch(self.words(seq), 0x80001018), (0x8009FA18, True))

    def test_unknown_or_wide_writes_break_the_chain(self):
        for at, word in ((4, 0xDCA20000),   # ld    $2,0($5) between lw and jr
                         (4, 0x44020000),   # mfc1  $2,$f0
                         (2, 0x64210100),   # daddiu $1,$1,0x100 between lui and addu
                         (4, 0x7C000000)):  # unknown encoding
            seq = list(self.STOCK)
            seq.insert(at, word)
            site = 0x80001000 + 4 * seq.index(0x00400008)
            with self.subTest(word=hex(word)):
                self.assertIsNone(dispatch(self.words(seq), site))

    def test_branch_into_chain(self):
        words = self.words(self.STOCK)
        found = label_vectors.chain(words, 0x80001010)
        self.assertFalse(label_vectors.entered(words, found, 0x80001010))
        words[0x80000FFC] = 0x10000003   # b 0x8000100C (the lw)
        self.assertTrue(label_vectors.entered(words, found, 0x80001010))

    def test_not_indexed(self):
        self.assertIsNone(dispatch(self.words([0x03E00008]), 0x80001000))      # jr $ra
        self.assertIsNone(dispatch(self.words([0x8C820000, 0x00400008]), 0x80001004))  # lw from a pointer
        broken = list(self.STOCK)
        broken[1] = 0x24010001                                                # addiu $1,$0,1, no lui
        self.assertIsNone(dispatch(self.words(broken), 0x80001010))


class WorkbenchCliTests(Fixture):
    """workbench.py check exits 0/1/2/3 like label_dispatch.py (media-free).

    A synthetic image holds the fixture's own code and vector at the stock
    locations; the catalog is patched to describe that fixture.
    """

    def cli(self, source, vector, image, end=None):
        import sys
        import workbench
        from layout import SIZE, layout
        src = self.out / "cli.c"
        src.write_text(source)
        ld = self.out / "cli.ld"
        ld.write_text(SYMBOLS)
        argv = ["workbench.py", "--rom", "unused", "check", "global", f"{PC:X}", f"{end or vector.end:X}",
                str(src), "--name", "probe", "--ld", str(ld), "--dir", str(self.out / "wb")]
        with patch.object(sys, "argv", argv), patch.object(workbench, "read_rom", lambda _: image), \
                patch.object(label_vectors, "catalog", lambda: (vector,)), \
                self.assertRaises(SystemExit) as done:
            workbench.main()
        return done.exception.code

    def image(self, code, data):
        from layout import SIZE, layout
        rom = bytearray(SIZE)
        regions = {r.name: r for r in layout()[0]}
        g = regions["global"]
        rom[g.start + PC - g.vma: g.start + PC - g.vma + len(code)] = code
        d = regions["resident_data_1"]
        rom[d.start + BASE - d.vma: d.start + BASE - d.vma + len(data)] = data
        return bytes(rom)

    def test_exit_statuses(self):
        v, code, data = self.place()
        stock = self.image(code, data)
        self.assertEqual(self.cli(GOTO, v, stock), 0)                          # exact, verified
        moved = bytearray(code)
        moved[-4:] = b"\x00\x00\x00\x01"
        self.assertEqual(self.cli(GOTO, v, self.image(bytes(moved), data)), 1)  # code residue
        self.assertEqual(self.cli(GOTO, replace(v, end=v.end + 4), stock, v.end), 2)  # owner extent refused
        self.assertEqual(self.cli(GOTO, replace(v, base=0x800AD000), stock), 2)  # placement refused
        self.assertEqual(self.cli("void probe(void) { this is not C }\n", v, stock), 3)
        self.assertEqual(self.cli(GOTO.replace("&&a4 }", "&&a4, 0 }"), v, stock), 3)
        self.assertEqual(self.cli("extern void f(int);\nvoid probe(void) { f(1); }\n", v, stock), 3)


class TrialClassificationTests(unittest.TestCase):
    """label_dispatch keeps rule failures apart from C-side failures."""

    def run_trial(self, source, **kw):
        import label_dispatch
        out = Path(self.enterContext(tempfile.TemporaryDirectory()))
        src = out / "t.c"
        src.write_text(source)
        return label_dispatch.run_trial(None, src, work=out / "w", **kw)

    def test_compile_error_is_a_trial_error(self):
        r = self.run_trial("void func_80028F3C(void) { this is not C }\n")
        self.assertEqual(r["status"], "trial")

    def test_missing_vector_is_a_trial_error(self):
        r = self.run_trial("extern void f(int);\nvoid func_80028F3C(void) { f(1); }\n")
        self.assertEqual((r["status"], r["reason"]), ("trial", "trial: missing label vector"))

    def test_uncataloged_owner_is_infrastructure(self):
        r = self.run_trial(GOTO, start=0x80000450, end=0x80000460, name="probe")
        self.assertEqual(r["status"], "infrastructure")
        self.assertIn("no cataloged label vector", r["reason"])


class DataOwnershipTests(unittest.TestCase):
    def test_build_claims_are_exclusive(self):
        claims = {}
        build.claim_data(claims, "resident_data_1", 8, 32, "rsp data")
        build.claim_data(claims, "resident_data_1", 40, 100, "label_vector 80028FA4")
        build.claim_data(claims, "resident_data_3", 8, 32, "switch")       # other region
        with self.assertRaisesRegex(ValueError, "overlaps rsp data"):
            build.claim_data(claims, "resident_data_1", 36, 8, "label_vector 80000000")
        with self.assertRaisesRegex(ValueError, "empty"):
            build.claim_data(claims, "resident_data_1", 200, 0, "nothing")


if __name__ == "__main__":
    unittest.main()
