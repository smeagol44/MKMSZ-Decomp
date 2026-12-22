"""Media-free checks for Prism III (tools/prism_atlas.py, prism_pairs.py, prism_report.py).

The study itself runs through ``python3 tools/prism_report.py --rom ROM --ps1 ZIP``.
These bodies are original and synthetic."""

from types import SimpleNamespace
import unittest

import prism_atlas as atlas
import prism_pairs as pairs
import prism_report as report

A0, A1, V0, V1, S0, SP, RA = 4, 5, 2, 3, 16, 29, 31
RETURN, NOP = 0x03E00008, 0


def imm(op, rt, rs, value):
    return op << 26 | rs << 21 | rt << 16 | value & 0xFFFF


def addiu(rt, rs, value):
    return imm(9, rt, rs, value)


def lw(rt, offset, rs):
    return imm(35, rt, rs, offset)


def sw(rt, offset, rs):
    return imm(43, rt, rs, offset)


def jal(target):
    return 3 << 26 | target >> 2 & 0x3FFFFFF


N, P = 0x80030000, 0x80040000              # caller addresses, N64 and PS1
HELPER = 0x400


def caller(base, literal=7, extra=()):
    """Store into a record, call a helper with a literal, return its result plus one."""
    return (addiu(SP, SP, -24), sw(RA, 16, SP), lw(V0, 8, A0), addiu(V0, V0, 1), sw(V0, 12, A0), *extra,
            jal(base + HELPER), addiu(A0, 0, literal),
            lw(RA, 16, SP), addiu(V0, V0, 1), RETURN, addiu(SP, SP, 24))


def helper():
    return addiu(V0, A0, 3), sw(V0, 0, A1), RETURN, NOP


def function(platform, start, code):
    return atlas.analyse(atlas.Function(platform, "global" if platform == "n64" else "resident", start, tuple(code)))


def images(left, right, linked=True):
    n64 = {f.key: f for f in left}
    ps1 = {f.key: f for f in right}
    world = atlas.Atlas(n64, ps1)
    if linked:
        for a, b in zip(sorted(n64), sorted(ps1)):
            world.accept(a, b, "shape")
    return pairs.Images(bytes(0xC00000), {"resident": (bytes(0xC8000), atlas.PS)}, world)


def world(ps1_code):
    left = [function("n64", N, caller(N)), function("n64", N + HELPER, helper())]
    right = [function("ps1", P, ps1_code), function("ps1", P + HELPER, helper())]
    return images(left, right), left[0], right[0]


class Correspondence(unittest.TestCase):
    def test_tokens_ignore_registers_and_offsets_but_keep_literals(self):
        self.assertEqual(atlas.token(lw(V0, 8, A0)), atlas.token(lw(V1, 0x338, S0)))
        self.assertNotEqual(atlas.token(addiu(A0, 0, 7)), atlas.token(addiu(A0, 0, 8)))
        self.assertEqual(atlas.token(0x00801021), atlas.token(0x00801025))    # both copies

    def test_sweep_follows_reach_past_an_early_return(self):
        code = (imm(4, 0, A0, 3), NOP, RETURN, NOP, addiu(V0, 0, 1), RETURN, NOP, addiu(V0, 0, 2), RETURN, NOP)
        found = atlas.sweep(code, N, N, N + 4 * len(code))
        self.assertEqual({a: len(c) for a, c in found.items()}, {N: 7, N + 28: 3})

    def test_calls_carry_a_pair_to_the_callee(self):
        left, right = function("n64", N, caller(N)), function("ps1", P, caller(P))
        a, b = function("n64", N + HELPER, helper()), function("ps1", P + HELPER, helper())
        found = atlas.build({f.key: f for f in (left, a)}, {f.key: f for f in (right, b)},
                            {left.key: (right.key,)})
        self.assertEqual(found.pairs[a.key], b.key)
        self.assertEqual(found.why[a.key], "call")


class PairedRuns(unittest.TestCase):
    def run_pair(self, code):
        im, a, b = world(code)
        return pairs.compare(im, a, b, range(4))

    def test_equal_bodies_agree_across_byte_orders(self):
        for v in self.run_pair(caller(P)):
            self.assertEqual((v.result, v.complete, v.numbers), ("agree", True, []))

    def test_a_changed_literal_is_reported_with_its_place(self):
        v = self.run_pair(caller(P, literal=9))[0]
        self.assertEqual(v.result, "numbers")
        self.assertEqual(v.numbers, [("argument", N + HELPER, 0, 7, 9)])

    def test_an_extra_call_is_a_difference(self):
        extra = jal(P + 0x800), NOP
        im, a, b = world(caller(P, extra=extra))
        self.assertEqual({v.result for v in pairs.compare(im, a, b, range(2))}, {"control"})

    def test_a_helper_inlined_on_one_side_is_entered(self):
        left = (addiu(SP, SP, -24), sw(RA, 16, SP), jal(N + HELPER), NOP, lw(RA, 16, SP), RETURN, addiu(SP, SP, 24))
        a, small = function("n64", N, left), function("n64", N + HELPER, helper())
        b = function("ps1", P, helper())
        im = images([a, small], [b], linked=False)
        im.atlas.accept(a.key, b.key, "shape")
        out = pairs.compare(im, a, b, range(3))
        self.assertEqual({v.result for v in out}, {"agree"})
        self.assertEqual({v.entered for v in out}, {1})

    def test_arguments_the_callee_never_reads_are_ignored(self):
        f = function("n64", N + HELPER, helper())
        self.assertEqual(pairs.inputs({f.key: f})[f.key], {A0, A1})

    def test_controller_words_after_the_stack_move_by_0x300(self):
        im, *_ = world(caller(P))
        left = function("n64", N, (lw(V0, 0x6E0, A0), RETURN, NOP))
        im.answers = {("global", N), ("resident", P)}
        right = function("ps1", P, (lw(V0, 0x3E0, A0), RETURN, NOP))
        for v in pairs.compare(im, left, right, range(4)):
            self.assertEqual(v.result, "agree")
        wrong = function("ps1", P, (lw(V0, 0x3E4, A0), RETURN, NOP))
        self.assertIn("numbers", {v.result for v in pairs.compare(im, left, wrong, range(8))})

    def test_single_edits_are_noticed(self):
        im, a, b = world(caller(P))
        found = list(pairs.sensitivity(im, a, b, (range(3), range(3, 6)), draws=8))
        self.assertGreaterEqual(sum(seen for _, _, seen, *_ in found) / len(found), .8)
        self.assertTrue(all(every for _, small, every, *_ in found if small))


def verdict(result, words=0, complete=True):
    return pairs.Verdict(result, complete, 1, [], visited=(1 << words) - 1)


class Report(unittest.TestCase):
    def classified(self, small, wide):
        """Class of a ten-word body for given small and wide verdicts."""
        a = function("n64", N, (NOP,) * 8 + (RETURN, NOP))
        b = function("ps1", P, (NOP,) * 8 + (RETURN, NOP))
        study = SimpleNamespace(atlas=images([a], [b]).atlas, n64={a.key: a})
        study.atlas.score[a.key] = 1.0
        return report.classify(study, a.key, small + wide)

    def test_wide_inputs_do_not_decide_the_class(self):
        few, half = [verdict("agree", 2)] * 3, [verdict("agree", 5)] * 3
        wide = [verdict("agree", 10), verdict("numbers", 10), *[verdict("agree", 10)] * 3]
        self.assertEqual(self.classified(few, wide), "partial")
        self.assertEqual(self.classified(half, wide), "same")
        unfinished = [verdict("agree", 10, complete=False)] * 3
        self.assertEqual(self.classified(unfinished, wide), "partial")

    def test_byte_swaps_need_both_shifts_and_both_masks(self):
        shift = [V0 << 16 | V1 << 11 | 24 << 6 | 2, V0 << 16 | V1 << 11 | 24 << 6]
        masks = [imm(12, V0, V0, 0xFF00), imm(15, V1, 0, 0xFF)]
        self.assertTrue(report.swaps(function("n64", N, shift + masks)))
        self.assertFalse(report.swaps(function("n64", N, shift + masks[:1])))

    def test_use_of_a_result(self):
        def use(*after):
            f = function("n64", N, (jal(N + HELPER), NOP, *after, RETURN, NOP))
            return atlas.narrowed(f, 0)
        self.assertEqual(use(imm(12, V0, V0, 0xFFFF)), "u16")
        self.assertEqual(use(V0 << 16 | V0 << 11 | 24 << 6), "s8")
        self.assertEqual(use(sw(V0, 0, S0)), "whole")
        self.assertEqual(use(addiu(V0, 0, 1), sw(V0, 0, S0)), "unseen")

    def test_ledgers_hold_no_code(self):
        for path in sorted(report.OUT.glob("*.tsv")):
            head, *lines = path.read_text().splitlines()
            self.assertTrue(lines, path)
            self.assertEqual({line.count("\t") for line in lines}, {head.count("\t")}, path)
            self.assertFalse({"code", "words", "asm"} & set(head.split("\t")), path)

    def test_subsystem_rows_add_up(self):
        for name in "subsystems.tsv", "layers.tsv":
            *parts, total = report.rows(report.OUT / name)
            for column in ("functions", "bytes", *report.CLASSES):
                self.assertEqual(sum(int(r[column]) for r in parts), int(total[column]), (name, column))


if __name__ == "__main__":
    unittest.main()
