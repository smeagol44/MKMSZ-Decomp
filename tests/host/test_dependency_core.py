"""Delta IX: the dependency core at function granularity, platform identities and host profile v2."""

from pathlib import Path
import shutil
import subprocess
import unittest

import dependency_core as dc
import platform_identity as pid

from tests.host.test_native_readiness import gcc_widths, tree


def word(op=0, rs=0, rt=0, rd=0, sh=0, fn=0, imm=None, target=None):
    """Assemble one MIPS word from fields, for synthetic routines."""
    if target is not None:
        return (op << 26) | (target >> 2 & 0x3FFFFFF)
    if imm is not None:
        return (op << 26) | (rs << 21) | (rt << 16) | (imm & 0xFFFF)
    return (op << 26) | (rs << 21) | (rt << 16) | (rd << 11) | (sh << 6) | fn


V0, A0, A1, A2, T0, T1, T2, RA, SP, AT = 2, 4, 5, 6, 8, 9, 10, 31, 29, 1
MFC0 = lambda rt, rd: word(16, 0, rt, rd)            # noqa: E731
MTC0 = lambda rt, rd: word(16, 4, rt, rd)            # noqa: E731
JR_RA = word(0, RA, 0, 0, 0, 8)
NOP = 0
CACHE = lambda op, base: word(47, base, op, imm=0)   # noqa: E731
BLEZ_A1 = word(6, A1, 0, imm=2)
OR_ = lambda d, s, t: word(0, s, t, d, 0, 37)        # noqa: E731
ADDU = lambda d, s, t: word(0, s, t, d, 0, 33)       # noqa: E731
AND_ = lambda d, s, t: word(0, s, t, d, 0, 36)       # noqa: E731
ANDI = lambda t, s, i: word(12, s, t, imm=i)         # noqa: E731
LUI = lambda t, i: word(15, 0, t, imm=i)             # noqa: E731
LW = lambda t, s, i: word(35, s, t, imm=i)           # noqa: E731
SW = lambda t, s, i: word(43, s, t, imm=i)           # noqa: E731
SB = lambda t, s, i: word(40, s, t, imm=i)           # noqa: E731


def code(words, start=0x80001000):
    return pid.decode(words, start)


ROUTINES = {
    "osGetCount": [MFC0(V0, 9), JR_RA, NOP],
    "__osDisableInt": [MFC0(T0, 12), word(9, 0, AT, imm=-2), AND_(T1, T0, AT), MTC0(T1, 12), ANDI(V0, T0, 1),
                       JR_RA, NOP],
    "__osRestoreInt": [MFC0(T0, 12), OR_(T0, T0, A0), MTC0(T0, 12), JR_RA, NOP],
    "osWritebackDCacheAll": [LUI(T0, 0x8000), CACHE(0x01, T0), JR_RA, NOP],
    "osInvalICache": [BLEZ_A1, ADDU(T0, A0, 0), ADDU(T1, A0, A1), CACHE(0x10, T0), CACHE(0x00, T0), JR_RA, NOP],
    "osInvalDCache": [BLEZ_A1, ADDU(T0, A0, 0), ADDU(T1, A0, A1), CACHE(0x15, T0), CACHE(0x11, T0),
                      CACHE(0x01, T0), JR_RA, NOP],
    "osWritebackDCache": [BLEZ_A1, ADDU(T0, A0, 0), ADDU(T1, A0, A1), CACHE(0x19, T0), CACHE(0x01, T0), JR_RA, NOP],
    "osGetIntMask": [MFC0(V0, 12), LUI(T1, 0xA430), LW(T1, T1, 12), OR_(V0, V0, T1), JR_RA, NOP],
    "osSetIntMask": [MFC0(T2, 12), LUI(T1, 0xA430), LW(T1, T1, 12), ANDI(T0, A0, 0x3F), SW(T0, T1, 12),
                     MTC0(T2, 12), JR_RA, NOP],
    "sprintf": [SW(A1, SP, 4), SW(A2, SP, 8), SW(7, SP, 12), word(3, target=0x80002000), NOP, SB(0, V0, 0),
                JR_RA, NOP],
}


class IdentityRuleTests(unittest.TestCase):
    def test_each_rule_accepts_its_contract_and_nothing_else(self):
        for name, words in ROUTINES.items():
            hits = [n for n, rule in pid.RULES.items() if rule(code(words))]
            self.assertEqual(hits, [name], name)

    def test_rules_reject_ordinary_game_code(self):
        leaf = [ADDU(V0, A0, A1), JR_RA, NOP]
        loader = [LUI(T0, 0x8000), LW(V0, T0, 16), JR_RA, NOP]
        caller = [word(3, target=0x80003000), NOP, JR_RA, NOP]
        for words in (leaf, loader, caller):
            self.assertEqual([n for n, r in pid.RULES.items() if r(code(words))], [])

    def test_get_count_needs_count_register(self):
        self.assertFalse(pid.r_get_count(code([MFC0(V0, 12), JR_RA, NOP])), "Status is not Count")

    def test_reads_tracks_writes(self):
        self.assertTrue(pid.reads(code([ADDU(V0, A0, 0)]), A0))
        self.assertFalse(pid.reads(code([ADDU(A0, 0, 0), ADDU(V0, A0, 0)]), A0), "written before read")

    def test_table_parses_and_rules_exist(self):
        table = pid.load()
        self.assertGreaterEqual(len(table), 12)
        for (scope, addr), r in table.items():
            self.assertIn(r["rule"], pid.RULES)
            self.assertIn(r["class"], pid.CLASSES)
            self.assertEqual(r["size"] % 4, 0)


class ProviderTests(unittest.TestCase):
    def test_labels_of_one_address_are_one_provider_and_identities_reclassify(self):
        temp, root = tree()
        with temp:
            (root / "config/symbols.ld").write_text(
                (root / "config/symbols.ld").read_text() +
                "animation_twin = 0x80001000;\nfunc_80001100 = 0x80001100;\nD_800A7000 = 0x800A7000;\n")
            import native_readiness as nr
            targets = nr.target_symbols(root)
            ident = {("global", 0x80001100): dict(name="osGetCount", **{"class": "libultra"})}
            canon = dc.canonical_providers(root, targets, ident)
        self.assertEqual(canon["func_80001000"]["key"], canon["animation_twin"]["key"])
        self.assertEqual(canon["func_80001000"]["cls"], dc.REVERSE)
        self.assertEqual(canon["func_80001100"]["cls"], dc.PLATFORM)
        self.assertEqual(canon["osRecvMesg"]["cls"], dc.PLATFORM)
        self.assertEqual(canon["func_8008A3E0"]["key"], "sdk:osAiSetFrequency", "an address inside a routine")
        self.assertEqual(canon["g_data"]["cls"], "target-data")

    def test_classify(self):
        canon = {"func_80001000": dict(cls=dc.REVERSE, key="global:80001000")}
        self.assertEqual(dc.classify("a", {"a": "u.c"}, set(), {}, canon), ("c", "u.c"))
        self.assertEqual(dc.classify("a", {"a": "u.c"}, {"u.c"}, {}, canon), (dc.C99, "u.c"))
        self.assertEqual(dc.classify("sqrtf", {}, set(), {}, canon)[0], "host-runtime")
        self.assertEqual(dc.classify("__udivdi3", {}, set(), {}, canon)[0], "host-runtime")
        self.assertEqual(dc.classify("func_80001000", {}, set(), {}, canon), (dc.REVERSE, "global:80001000"))
        self.assertEqual(dc.classify("nowhere", {}, set(), {}, canon)[0], dc.UNRESOLVED)


class GraphTests(unittest.TestCase):
    def graph(self):
        # f1 <-> f2 form the core, both need code X; f3 needs the platform; f4 depends on f1.
        hard = {"f1": {(dc.REVERSE, "X")}, "f2": set(), "f3": {(dc.PLATFORM, "osRecvMesg")}, "f4": set(),
                "f5": set()}
        deps = {"f1": {"f2"}, "f2": {"f1"}, "f3": set(), "f4": {"f1"}, "f5": set()}
        exact = {n: (n, 10) for n in hard}
        return hard, deps, exact

    def test_scenarios_and_core(self):
        hard, deps, exact = self.graph()
        self.assertEqual(dc.tally(dc.closed_nodes(hard, deps), exact)["functions"], 1)
        self.assertEqual(dc.tally(dc.closed_nodes(hard, deps, (dc.PLATFORM,)), exact)["functions"], 2)
        self.assertEqual(dc.tally(dc.closed_nodes(hard, deps, (dc.PLATFORM,), {"X"}), exact)["functions"], 5)
        needs, comps = dc.reach_needs(hard, deps)
        self.assertEqual(needs["f4"], frozenset({(dc.REVERSE, "X")}), "reached through the core")
        self.assertEqual(needs["f2"], frozenset({(dc.REVERSE, "X")}))
        core = dc.function_core(comps, exact, needs, deps)
        self.assertEqual((core["functions"], core["dependents"]), (2, 1))
        self.assertEqual(core["needs"], {dc.REVERSE: ["X"]})

    def test_rank_reverse_counts_sole_blockers(self):
        hard, deps, exact = self.graph()
        needs, _ = dc.reach_needs(hard, deps)
        ranked, every = dc.rank_reverse(hard, deps, exact, needs, {"X": 600}, (dc.PLATFORM,))
        self.assertEqual(ranked[0]["key"], "X")
        self.assertEqual((ranked[0]["unlocks"], ranked[0]["sole_blocker_of"], ranked[0]["size"]), (3, 3, 600))


class DeclarationTests(unittest.TestCase):
    sizes = {("Actor", 32): 400, ("Actor", 64): 560}

    def call(self, caller, callee, bits=64):
        return dc.call_difference(caller, callee, bits, self.sizes)

    def test_split_function(self):
        self.assertEqual(dc.split_function("int (short, void (*)(void))"), ("int", ["short", "void (*)(void)"]))
        self.assertIsNone(dc.split_function("void (*)(void)"), "a pointer to a function is data")
        self.assertIsNone(dc.split_function("unsigned int"))

    def test_scalar(self):
        self.assertEqual(dc.scalar("unsigned short", 64, {}), ("int", 2))
        self.assertEqual(dc.scalar("long", 64, {}), ("int", 8))
        self.assertEqual(dc.scalar("long", 32, {}), ("int", 4))
        self.assertEqual(dc.scalar("struct Actor *", 64, {}), ("pointer", 8))
        self.assertEqual(dc.scalar("const volatile unsigned char", 32, {}), ("int", 1))
        self.assertEqual(dc.scalar("int [4]", 32, {}), ("array:int", 16))
        self.assertEqual(dc.scalar("struct Actor", 64, self.sizes), ("record:Actor", 560))

    def test_calls_against_the_definition(self):
        self.assertEqual(self.call("int (int)", "unsigned short (int)"), "narrow-return")
        self.assertEqual(self.call("unsigned short (int)", "int (int)"), "same-abi", "the caller truncates")
        self.assertEqual(self.call("void (int)", "int (int)"), "ignored-return")
        self.assertEqual(self.call("int (int)", "void (int)"), "class")
        self.assertEqual(self.call("void (int, int)", "void (unsigned short, short)"), "same-abi", "promotion")
        self.assertEqual(self.call("int (struct Actor *)", "unsigned char *(struct Actor *)"), "pointer-int")
        self.assertEqual(self.call("int (struct Actor *)", "unsigned char *(struct Actor *)", 32), "same-abi")
        self.assertEqual(self.call("void (int)", "void (int, int)"), "arity")
        self.assertEqual(self.call("void ()", "void (int)"), "unprototyped")
        self.assertEqual(self.call("void (float)", "void (int)"), "class")

    def test_data_views(self):
        self.assertEqual(dc.value_difference("char []", "unsigned int", 32, {}, "data"), "reinterpret")
        self.assertEqual(dc.value_difference("unsigned int", "int", 64, {}, "data"), "same-abi")
        self.assertEqual(dc.value_difference("unsigned char *", "int", 64, {}, "data"), "pointer-int")

    def test_agreement_uses_the_definition(self):
        uses = {"a.c": dict(decls=[dict(name="f", kind="function", type="unsigned short (int)", defined=True,
                                         implicit=False, file="a.c")]),
                "b.c": dict(decls=[dict(name="f", kind="function", type="int (int)", defined=False,
                                         implicit=False, file="b.c"),
                                    dict(name="g", kind="function", type="int (void)", defined=False,
                                         implicit=True, file="b.c")]),
                "c.c": dict(decls=[dict(name="f", kind="function", type="void (int)", defined=False,
                                         implicit=False, file="c.c")])}
        out = dc.declaration_agreement(uses, dict(types={}))
        self.assertEqual([d["symbol"] for d in out], ["f"], "implicit declarations are not declarations")
        self.assertEqual(out[0]["verdict"], {"32": "narrow-return", "64": "narrow-return"})

    def test_resolve_typedefs(self):
        tds = {"u16": "unsigned short", "Controller": "struct Controller", "Anon": None,
               "Process": "void (*)(void)"}
        self.assertEqual(dc.resolve_typedefs("Controller *(u16, Process)", tds),
                         "struct Controller *(unsigned short, void (*)(void))")
        self.assertEqual(dc.resolve_typedefs("Anon *", tds), "struct Anon *")
        self.assertEqual(dc.resolve_typedefs("struct Controller", tds), "struct Controller")


class ProfileTests(unittest.TestCase):
    def test_prototypes_keep_line_numbers(self):
        import tempfile
        with tempfile.TemporaryDirectory() as t:
            root = Path(t)
            (root / "src").mkdir()
            (root / "src/u.c").write_text('#include "a.h"\n#include "b.h"\nint x;\nint y(void) { return z(); }\n')
            dc.apply_prototypes(root, "src/u.c", ["extern int z (void);"])
            text = (root / "src/u.c").read_text()
        self.assertIn("extern int z (void);\n#line 3\nint x;", text)

    def test_v2_flags_downgrade_only_the_c89_conversions(self):
        strict = ["-Werror=implicit-function-declaration", "-Werror=int-conversion",
                  "-Werror=incompatible-pointer-types", "-Werror=implicit-int"]
        flags = dc.v2_flags(strict)
        self.assertIn("-Werror=implicit-function-declaration", flags)
        self.assertIn("-Werror=implicit-int", flags)
        self.assertIn("-Wno-error=int-conversion", flags)
        self.assertNotIn("-Werror=int-conversion", flags)


@unittest.skipUnless(gcc_widths(), "needs host GCC with -m32 and -m64")
class MeasureTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.temp, cls.root = tree()
        cls.result = dc.measure(cls.root, "gcc", 2, layouts=bool(shutil.which("clang")))

    @classmethod
    def tearDownClass(cls):
        cls.temp.cleanup()

    def test_profile_v2_compiles_the_implicit_declaration(self):
        for bits in ("32", "64"):
            c = self.result["widths"][bits]["compile"]
            self.assertIn("src/n64/resident/beta/f.c", c["v1_pending"])
            self.assertEqual(c["failed_v2"], [], "f.c gains g_def's prototype")
        protos = self.result["prototypes"]["src/n64/resident/beta/f.c"]["prototypes"]
        self.assertEqual(protos, ["extern int g_def (void);"])

    def test_core_and_scenarios(self):
        w = self.result["widths"]["64"]
        core = w["function_core"]
        self.assertEqual(core["functions"], 2, "h_fn and i_fn")
        self.assertEqual(core["needs"], {dc.PLATFORM: ["sdk:osRecvMesg"]})
        by = {s["scenario"]: s["functions"] for s in w["scenarios"]}
        self.assertGreater(by["platform layer"], by["nothing supplied"])
        self.assertEqual(w["reverse_all"][0]["key"], "global:80001000")

    def test_full_link_binds_by_class(self):
        for bits in ("32", "64"):
            fl = self.result["widths"][bits]["full_link"]
            self.assertTrue(fl["ok"], fl["errors"])
            self.assertEqual(fl["providers_by_class"].get(dc.REVERSE), ["global:80001000"])

    @unittest.skipUnless(shutil.which("clang"), "needs Clang for layouts and declarations")
    def test_ledger_row(self):
        self.assertEqual(self.result["ast"]["failed"], [])
        self.assertEqual(self.result["ast"]["ok"], self.result["units"])
        row = dc.history_row(self.result)
        self.assertEqual(set(row), set(dc.COUNTS))
        self.assertEqual(row["full_link_64"], 1)


@unittest.skipUnless(gcc_widths() and shutil.which("clang"), "needs host GCC with -m32 and -m64 and Clang")
class IncompleteEvidenceTests(unittest.TestCase):
    """Mark's review of 529f2c38: partial evidence must never produce a ledger row."""

    def test_a_failed_ast_withholds_the_row(self):
        from unittest.mock import patch
        real = dc.ast_pass
        temp, root = tree()
        with temp, patch.object(dc, "ast_pass", side_effect=lambda clang, r, rel, records:
                                None if rel.stem == "e" else real(clang, r, rel, records)):
            result = dc.measure(root, "gcc", 2, link=False)
        self.assertEqual(result["evidence"], "partial")
        self.assertEqual(result["ast"]["failed"], ["src/n64/resident/beta/e.c"])
        self.assertEqual(result["ast"]["ok"], result["units"] - 1)
        with self.assertRaisesRegex(ValueError, "incomplete"):
            dc.history_row(result)

    def test_every_ast_failing_withholds_the_row(self):
        from unittest.mock import patch
        temp, root = tree()
        with temp, patch.object(dc, "ast_pass", return_value=None):
            result = dc.measure(root, "gcc", 2, link=False)
        self.assertEqual(result["ast"]["ok"], 0)
        self.assertNotEqual(result["evidence"], "measured")
        with self.assertRaises(ValueError):
            dc.history_row(result)

    def test_links_not_run_withhold_the_row(self):
        temp, root = tree()
        with temp:
            result = dc.measure(root, "gcc", 2, link=False)
        self.assertEqual((result["evidence"], result["links"]), ("measured", "not run"))
        self.assertIsNone(result["widths"]["64"]["full_link"], "not run, not a failure")
        with self.assertRaisesRegex(ValueError, "links not measured"):
            dc.history_row(result)

    def test_row_refuses_partial_options(self):
        for flags in (["--row", "--no-link"], ["--row", "--no-layouts"]):
            with self.assertRaises(SystemExit) as e:
                dc.main(flags)
            self.assertEqual(e.exception.code, 2, flags)


if __name__ == "__main__":
    unittest.main()
