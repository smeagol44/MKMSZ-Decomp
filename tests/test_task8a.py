from collections import Counter
from pathlib import Path
import unittest

from extent import leaf
from frontier import identity
from layout import digest, rows
from review import JR_RA
from rewrite import indexed, locals_by_address, preserved_argument
from unlinked import stack_view, switch_view


class RecoveryTests(unittest.TestCase):
    def test_baseline_and_holds(self):
        original = Path("config/matches.sha256").read_bytes().splitlines(keepends=True)[:887]
        self.assertEqual(digest(b"".join(original)),
                         "a601e2a7306a06dac57002f61983baa0ffe257614345c6a94e2d5e333d45836a")
        review = rows("experiments/task8a_review.tsv")
        self.assertEqual(len(set(map(identity, review))), 187)
        self.assertEqual(Counter(x["prior"] for x in review),
                         dict(weak=85, unclean=36, build=3, diff=3, ido=57, guided=2,
                              **{"open-review": 1}))
        added = {identity(r): int(r["bytes"]) for r in review if r["accepted"] == "1"}
        self.assertEqual((len(added), sum(added.values())), (102, 8108))
        manifest = {(r["scope"], r["start"]): int(r["end"], 16) - int(r["start"], 16)
                    for r in rows("config/functions.tsv") if r["status"] == "match"}
        self.assertTrue(added.items() <= manifest.items())
        for r in review:
            if r["evidence"] in ("weak", "open-review", "sdk-review"):
                self.assertEqual(r["accepted"], "0")
            if r["evidence"] == "referenced-return":
                self.assertNotEqual(r["pointer_rom"], "-")

    def test_bare_return_requires_reference_and_successor_in_its_bank(self):
        key = ("overlay_earth", 0x802ECE30)
        end = (key[0], key[1] + 8)
        words = [JR_RA, 0]
        self.assertEqual(leaf(key, words, {}, {end}, {key}, JR_RA), "weak")
        ptr = {key: [123]}
        self.assertEqual(leaf(key, words, ptr, {("overlay_fire", end[1])}, set(), JR_RA), "weak")
        self.assertEqual(leaf(key, words, ptr, {end}, set(), 0), "referenced-return")
        self.assertEqual(leaf(key, [0, JR_RA, 0], {}, {(key[0], key[1]+12)}, {key}, 0), "weak")

    def test_element_width_and_signed_low(self):
        access = "M2C_FIELD(((a->field78 * 2) + 0x800A0000), u16 *, -0x474)"
        decls = []
        self.assertEqual(indexed(access, decls, {}), "field_8009FB8C[a->field78]")
        self.assertEqual(decls, ["extern u16 field_8009FB8C[];"])
        wrong = access.replace("* 2", "* 4")
        self.assertEqual(indexed(wrong, [], {}), wrong)
        self.assertEqual(locals_by_address("    int sp10;\n    read(&sp10);"),
                         "    int value;\n    read(&value);")
        self.assertEqual(locals_by_address("    read(&sp10);"), "    read(&sp10);")

    def test_call_specific_register_lifetime(self):
        body = ("actor_clear_motion(g_current_controller->actor);\n"
                "    func_800328FC(M2C_ERROR(/* Read from unset register $a0 */));")
        asm = "jal func_8002B1C0\n sh $zero, 0x6AA($v0)\n jal func_800328FC\n nop"
        self.assertIn("live_a0", preserved_argument(body, [], asm))
        self.assertEqual(preserved_argument(body, [], asm.replace("nop", "move $a0, $v1")), body)

    def test_overlapping_frame(self):
        code = "int f(void)\n{\n    s32 sp1C;\n    sp1C = 5;\n    return unksp1E + unksp1F;\n}\n"
        asm = ("    addiu $sp, $sp, -0x20\n    sw $v0, 0x1C($sp)\n"
               "    lhu $v1, 0x1E($sp)\n    lbu $v0, 0x1F($sp)")
        issues = []
        text, count = stack_view(code, asm, issues=issues)
        self.assertEqual((count, issues), (2, []))
        self.assertEqual(text.count("u64 frame[4]"), 1)
        self.assertIn("*(s32 *)((u8 *)frame + 0x1C)", text)
        self.assertIn("*(u16 *)((u8 *)frame + 0x1E)", text)
        self.assertIn("*(u8 *)((u8 *)frame + 0x1F)", text)
        self.assertEqual(stack_view(code, asm.replace("0x1E", "0x1D")), (code, 0))
        self.assertEqual(stack_view(code, asm + "\n    lh $v1, 0x1E($sp)", issues=issues), (code, 0))
        self.assertEqual(issues, [("unksp1E", "0x1E", "mixed-signedness", "-", "16", "lh,lhu")])

    def test_conflicting_stack_widths_reject_entire_frame(self):
        code = "int f(void)\n{\n    s32 sp1C;\n    sp1C = 5;\n    return unksp1E + (u8) sp1C;\n}\n"
        frame = "    addiu $sp, $sp, -0x20\n"
        accesses = ["    sw $v0, 0x1C($sp)", "    lhu $v1, 0x1E($sp)",
                    "    lbu $v1, 0x1C($sp)", "    lbu $v0, 0x1C($sp)"]
        for order in (accesses, reversed(accesses)):
            issues = []
            self.assertEqual(stack_view(code, frame + "\n".join(order), issues=issues), (code, 0))
            self.assertEqual(issues, [("sp1C", "0x1C", "mixed-widths", "s32", "8,32", "lbu,sw")])

    def test_stack_issues_in_offset_order(self):
        code = "int f(void)\n{\n    s32 sp10;\n    return sp10 + unksp8 + unksp13 + unksp20;\n}\n"
        asm = ("    addiu $sp, $sp, -0x20\n    lw $v0, 0x20($sp)\n"
               "    lh $v0, 0x13($sp)\n    lbu $v1, 0x10($sp)")
        issues = []
        self.assertEqual(stack_view(code, asm, issues=issues), (code, 0))
        self.assertEqual(issues, [
            ("unksp8", "0x8", "missing-width", "-", "-", "-"),
            ("sp10", "0x10", "declaration-width", "s32", "8", "lbu"),
            ("unksp13", "0x13", "misaligned", "-", "16", "lh"),
            ("unksp20", "0x20", "out-of-frame", "-", "32", "lw"),
        ])

    def test_table_indices_must_be_complete(self):
        code = ("/* gotos-only mode */\n    v = i * 4;\n"
                "    switch (*(&jtbl_800A1234 + v)); /* unable to parse jump table */\n"
                "case 0:\ncase 1:\n    return;\n}\n")
        self.assertTrue(switch_view(code, [(1, 0x800A1234, [2, 2])])[1])
        self.assertFalse(switch_view(code, [(1, 0x800A1234, [2, 2, 3])])[1])
        self.assertFalse(switch_view(code, [(1, 0x800A1238, [2, 2])])[1])

    def test_diagnostic_identity(self):
        old = {identity(r) for r in rows("experiments/task6_large.tsv") if r["method"] == "unlinked"}
        new = rows("experiments/task8a_unlinked.tsv")
        self.assertEqual(set(map(identity, new)), old)
        self.assertEqual(len(new), 144)
        self.assertEqual(sum(r["edits"] != "-" for r in new), 28)
        self.assertEqual(sum(int(r["slots"]) for r in new), 86)
