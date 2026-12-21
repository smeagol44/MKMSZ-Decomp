"""Delta III: GCC 2.7.2 layout fixture and the whole-ROM selector writer scan.

Synthetic sources and instruction words only. No game data.
"""
import subprocess
import tempfile
import unittest
from pathlib import Path

import native
from unittest.mock import patch

import dispatch_alias
from dispatch_alias import ENTRY, POOL, STRIDE, check, reconcile, scan
from norm_diff import compare

# Shape of the 80028F3C fall loop: a guarded arm that leaves the loop, a
# second test with its own skip label, then the back edge.
FALL = """extern unsigned short *inp; extern int *act;
extern void w(int), vel(int), noise(void), air(void), land(void);
void f(void)
{
    int in;
    w(4);
fall_loop:
    w(2);
    in = *inp;
    if (in & 0x1000) {
        noise();
        if (*act & 0x10)
            goto fall_left;
        vel(0x1CCCC);
        goto landed;
    }
    if (in & 0x4000)
        air();
%s
    goto fall_loop;
landed:
    land();
    return;
fall_left:
    vel(-0x1CCCC);
    goto landed;
}
"""


def cc1(source, work):
    src, pp, asm = work / "fx.c", work / "fx.i", work / "fx.s"
    src.write_text(source)
    subprocess.run(["cpp", "-P", "-undef", "-nostdinc", str(src), "-o", str(pp)], check=True)
    args = [str(native.GCC / "cc1"), "-quiet", *native.FLAGS, "-O2", str(pp), "-o", str(asm)]
    try:
        subprocess.run(args, check=True)
    except OSError as e:
        if e.errno != 8:
            raise
        subprocess.run(["qemu-i386", *args], check=True)
    return [line.split() for line in asm.read_text().splitlines()
            if line.startswith("\t") and not line.startswith("\t.")]


class DeadStoreLayoutTest(unittest.TestCase):
    """jump.c's "if (foo) bar; else break;" swap moves the arm out of the
    loop. A store before the back edge (dead, removed later by flow) keeps
    the second test's skip label in use, so the swap doesn't fire and the
    arm stays inline with its own jump, as in the ROM at 8002AED4."""

    def layout(self, tail):
        with tempfile.TemporaryDirectory() as tmp:
            ins = cc1(FALL % tail, Path(tmp))
        text = [" ".join(i) for i in ins]
        test = next(k for k, t in enumerate(text) if t.startswith("andi") and t.endswith(",0x1000"))
        # The arm is inline when its first call precedes the second test's call.
        return text, ins[test + 1][0], text.index("jal noise") < text.index("jal air")

    def test_arm_moves_out_of_line_without_the_store(self):
        ins, branch, inline = self.layout("")
        self.assertEqual(branch, "bne")
        self.assertFalse(inline)

    def test_dead_store_keeps_arm_inline(self):
        ins, branch, inline = self.layout("    in = 0;")
        self.assertEqual(branch, "beq")
        self.assertTrue(inline)
        # flow deleted the store: no register is cleared anywhere.
        self.assertFalse(any(t.startswith("move") and t.endswith(",$0") for t in ins))


def i_type(op, rs, rt, imm):
    return (op << 26) | (rs << 21) | (rt << 16) | (imm & 0xFFFF)


SB, SH, SW, SD, SWL, LW, ADDIU, LUI, SLT = 0x28, 0x29, 0x2B, 0x3F, 0x2A, 0x23, 0x09, 0x0F, 0


def words(*ws, unit="global", base=0x80001000, function="probe"):
    return [(unit, base + 4 * k, w, function) for k, w in enumerate(ws)]


class WriterScanTest(unittest.TestCase):
    def test_overlap_by_width(self):
        cases = {
            i_type(SH, 4, 2, 0x6DC): True,
            i_type(SH, 4, 2, 0x6DE): False,
            i_type(SB, 4, 2, 0x6DD): True,
            i_type(SW, 4, 2, 0x6DC): True,
            i_type(SW, 4, 2, 0x6D8): False,
            i_type(SD, 4, 2, 0x6D8): True,
            i_type(SWL, 4, 2, 0x6DF): True,   # conservative unaligned range
        }
        for word, hit in cases.items():
            with self.subTest(word=f"{word:08X}"):
                self.assertEqual(bool(scan(words(word))["overlap"]), hit)

    def test_tail_pointer_used_as_base(self):
        base = scan(words(i_type(ADDIU, 4, 2, 0x6DC), i_type(SH, 2, 0, 0)))["address"]
        self.assertEqual([a["base"] for a in base], [True])
        slt = (4 << 21) | (2 << 16) | (2 << 11) | 0x2A          # slt $v0, $a0, $v0
        arith = scan(words(i_type(ADDIU, 3, 2, 0x6D6), slt, i_type(ADDIU, 0, 2, 1)))["address"]
        self.assertEqual([a["base"] for a in arith], [False])

    def test_entry_pair_and_jal(self):
        hi, lo = (ENTRY + 0x8000) >> 16, ENTRY & 0xFFFF
        jal = (3 << 26) | ((ENTRY >> 2) & 0x3FFFFFF)
        report = scan(words(i_type(LUI, 0, 5, hi), i_type(ADDIU, 5, 5, lo), jal))
        self.assertEqual([e["kind"] for e in report["entry"]], ["pair", "jal"])

    def test_pool_address_at_selector_fails(self):
        target = POOL + 3 * STRIDE + 0x6DC
        hi, lo = (target + 0x8000) >> 16, target & 0xFFFF
        report = scan(words(i_type(LUI, 0, 1, hi), i_type(SH, 1, 0, lo)))
        self.assertEqual([(p["record"], p["offset"]) for p in report["pool"]], [(3, 0x6DC)])
        report.update(words=2, c_text=[], reconcile=dict(extra={}, unmatched=[], missing=[]))
        self.assertTrue(any("absolute pool address" in b for b in check(report)))

    def test_check_fails_closed(self):
        report = scan(words(i_type(SW, 4, 2, 0x6DC)))
        report.update(words=1, c_text=[])
        bad = check(report)
        self.assertTrue(any("store reaching the selector" in b for b in bad))
        self.assertIn("census reconciliation missing", bad)
        self.assertIn("no code words scanned", check(dict(scan([]), words=0, c_text=[],
                                                              reconcile=dict(extra={}, unmatched=[], missing=[]))))

    def test_reconcile_flags_extra_stores(self):
        report = dict(scan(words(i_type(SH, 4, 2, 0x6DC))), words=1, c_text=[],
                      reconcile=dict(extra={"unit": (2, 1)}, unmatched=["global 80001000"], missing=["other"]))
        bad = " ".join(check(report))
        for text in ("2 ROM stores", "not in the direct census", "has no ROM store"):
            self.assertIn(text, bad)


class ReconcileTest(unittest.TestCase):
    """A full `make asm` listing also contains matched C functions; each
    store must be counted once, as C when a manifest row owns it."""

    def test_categories_are_disjoint(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "config").mkdir()
            (root / "config" / "functions.tsv").write_text(
                "start\tend\tunit\tname\tstatus\tcompiler\tscope\n"
                "80001000\t80001010\tunit_a\tf\tmatch\tgcc\tglobal\n")
            report = scan(words(i_type(SH, 4, 2, 0x6DC), nop_word(), nop_word(), nop_word(),
                                i_type(SH, 4, 0, 0x6DC)))
            listing = [dict(unit="global.s", pc=0x80001000), dict(unit="global.s", pc=0x80001010)]
            sites = [dict(where="src/unit_a.c:3", text="0", value=0)]
            with patch.object(dispatch_alias, "asm_census", return_value=(listing, [], [])), \
                    patch.object(dispatch_alias, "c_census", return_value=(sites, [], [])):
                rec = reconcile(report, root, ["global"])
        self.assertEqual((rec["c_stores"], rec["asm_stores"], rec["unmatched"], rec["total"]), (1, 1, [], 2))
        report.update(words=5, c_text=[], reconcile=rec)
        self.assertEqual(check(report), [])
        report["reconcile"] = dict(rec, asm_stores=2)
        self.assertTrue(any("don't add up" in b for b in check(report)))


def nop_word():
    return 0


class NormDiffTest(unittest.TestCase):
    """One inserted word costs one edit, not one per shifted branch."""

    def test_branch_drift_is_not_an_edit(self):
        import struct
        nop, ret = 0, 0x03E00008
        beq = lambda off: 0x10000000 | (off & 0xFFFF)  # noqa: E731
        j = lambda tgt: (2 << 26) | ((tgt >> 2) & 0x3FFFFFF)  # noqa: E731
        base = 0x80001000
        want = [beq(3), nop, j(base + 16), nop, ret, nop]
        got = [nop, beq(3), nop, j(base + 20), nop, ret, nop]
        pack = lambda ws: struct.pack(f">{len(ws)}I", *ws)  # noqa: E731
        edits, ops, _, _ = compare(pack(want), base, pack(got), base)
        self.assertEqual(edits, 1)
        self.assertEqual(len(ops), 1)


if __name__ == "__main__":
    unittest.main()
