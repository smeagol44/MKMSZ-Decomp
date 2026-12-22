"""Delta VIII: compile, link and verified levels of native readiness."""

from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

import native_readiness as nr


def gcc_widths():
    for bits in (32, 64):
        p = subprocess.run(["gcc", f"-m{bits}", "-fsyntax-only", "-x", "c", "-"], input="int x;",
                           capture_output=True, text=True) if shutil.which("gcc") else None
        if p is None or p.returncode:
            return False
    return True


HEADER = """typedef struct { void *link; int kind; } Rec;
typedef char check_rec[sizeof(Rec) == 8 ? 1 : -1];
typedef struct { int first; int second; } Prim;
extern int g_data;
"""

UNITS = {
    # a -> b -> target data: link-closed with a data image.
    "resident/alpha/a.c": "int b_mul(int);\nint a_add(int x) { return b_mul(x) + 1; }\n",
    "resident/alpha/b.c": '#include "rec.h"\nint b_mul(int x) { return x * 2 + g_data; }\n',
    # c -> unrecovered target code.
    "resident/alpha/c.c": "void func_80001000(void);\nvoid c_call(void) { func_80001000(); }\n",
    # d binds a MIPS register: rejected unmodified, compiles under the host profile.
    "resident/beta/d.c": "int d_reg(int x) { register int r __asm__(\"$16\") = x; "
                         "__asm__(\"\" : : \"r\"(r) : \"$17\"); return r; }\n",
    # e includes the asserted pointer-bearing record and reads it.
    "resident/beta/e.c": '#include "rec.h"\nint e_kind(Rec *r) { return r->kind; }\n',
    # offsetof of a member after a pointer differs at -m64; a primitive-only record does not;
    # an anonymous record cannot be resolved from the source and stays unmeasured.
    "resident/beta/l.c": '#include "rec.h"\nunsigned long l_off(void) { return __builtin_offsetof(Rec, kind); }\n',
    "resident/beta/m.c": '#include "rec.h"\nunsigned long m_off(void) { return __builtin_offsetof(Prim, second); }\n',
    "resident/beta/n.c": "unsigned long n_off(void) { return __builtin_offsetof(struct { char *p; int q; }, q); }\n",
    # f fails GCC 14's implicit declaration error; g defines what it calls.
    "resident/beta/f.c": "int f_call(void) { return g_def(); }\n",
    "resident/beta/g.c": "int g_def(void) { return 3; }\n",
    # j: one function closes at function granularity, its unit does not.
    "resident/alpha/j.c": "void func_80001000(void);\nint j_ok(int x) { return x; }\n"
                          "void j_bad(void) { func_80001000(); }\n",
    # k calls b_mul through a linker alias at the same address.
    "resident/alpha/k.c": "int b_alias(int);\nint k_use(int x) { return b_alias(x); }\n",
    # h and i call each other; h also needs the SDK.
    "resident/gamma/h.c": "int i_fn(int);\nvoid osRecvMesg(void);\n"
                          "int h_fn(int x) { if (x) osRecvMesg(); return x ? i_fn(x - 1) : 0; }\n",
    "resident/gamma/i.c": "int h_fn(int);\nint i_fn(int x) { return x ? h_fn(x - 1) : 1; }\n",
}

FUNCTIONS = [("a", "a_add"), ("b", "b_mul"), ("c", "c_call"), ("d", "d_reg"), ("e", "e_kind"),
             ("f", "f_call"), ("g", "g_def"), ("h", "h_fn"), ("i", "i_fn"),
             ("j", "j_ok"), ("j", "j_bad"), ("k", "k_use"), ("l", "l_off"), ("m", "m_off"), ("n", "n_off")]


def tree():
    temp = tempfile.TemporaryDirectory()
    root = Path(temp.name)
    inc = root / "src/n64/include"
    inc.mkdir(parents=True)
    (inc / "rec.h").write_text(HEADER)
    for rel, text in UNITS.items():
        path = root / "src/n64" / rel
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)
    cfg = root / "config"
    cfg.mkdir()
    lines = ["start\tend\tunit\tname\tstatus\tcompiler\tscope"]
    for k, (unit, name) in enumerate(FUNCTIONS):
        lines.append(f"{0x80002000 + 16 * k:08X}\t{0x80002010 + 16 * k:08X}\t{unit}\t{name}\tmatch\tgcc\tglobal")
    (cfg / "functions.tsv").write_text("\n".join(lines) + "\n")
    (cfg / "files.tsv").write_text("id\tstart\tend\tflag\n")
    (cfg / "overlays.tsv").write_text("id\tscope\ttext_end\n")
    (cfg / "sdk.tsv").write_text("start\tsize\tname\n8008F1A0\t16\tosRecvMesg\n8008A3D0\t296\tosAiSetFrequency\n")
    (cfg / "context.tsv").write_text("start\tsize\tname\tsha256\n8007CA64\t56\tcontext_save\t0\n")
    (cfg / "symbols.ld").write_text("g_data = 0x800A6000;\nfunc_80001000 = 0x80001000;\nosRecvMesg = 0x8008F1A0;\n"
                                    "func_8008A3E0 = 0x8008A3E0;\ncontext_save = 0x8007CA64;\n"
                                    "b_alias = 0x80002010;\n")
    return temp, root


class TransformTests(unittest.TestCase):
    def test_host_profile_strips_bindings_and_barrier_clobbers_only(self):
        text = ('register int a __asm__("$16"), b __asm__("$17");\n'
                '__asm__("" : "=r"(a) : "0"(a) : "$21", "memory");\n'
                '__asm__ volatile("sync" : : : "$2");\n'
                'typedef char check_x[sizeof(int) == 8 ? 1 : -1];\n')
        out, n = nr.host_profile(text)
        self.assertEqual(out.count("\n"), text.count("\n"))
        self.assertIn("register int a, b;", out)
        self.assertIn('"0"(a) :', out)
        self.assertIn('"memory");', out.split("\n")[1])
        self.assertNotIn('"$21"', out)
        self.assertIn('"sync" : : : "$2"', out, "a non-empty template is per-site review, not stripped")
        self.assertIn("check_x[1]", out)
        self.assertEqual(n, 3)

    def test_runtime_helpers(self):
        for name in ("__udivdi3", "__moddi3", "__ashldi3", "__fixunsdfdi", "__floatdisf"):
            self.assertTrue(nr.LIBGCC_HELPER.fullmatch(name), name)
        for name in ("__osSiRawReadIo", "__udiv", "memcpy_fast"):
            self.assertFalse(nr.LIBGCC_HELPER.fullmatch(name), name)
        self.assertEqual(nr.classify_ref("sqrtf", {}, set(), {}), "host-runtime")
        self.assertEqual(nr.classify_ref("sinf", {}, set(), {"sinf": dict(kind="target-code")}), "target-code")

    def test_successive_diagnostic_arrays(self):
        self.assertEqual(nr.diagnostics(""), [])
        self.assertEqual(nr.diagnostics("[]\n[]\n"), [], "GCC 14 prints one array per context")
        two = nr.diagnostics('[]\n[{"kind": "error", "message": "invalid register name"}]\n')
        self.assertEqual([e["kind"] for e in two], ["error"])
        for bad in ("cc1: internal compiler error", "[]\ntrailing text", '{"kind": "error"}', "[1]"):
            with self.assertRaises(RuntimeError, msg=bad):
                nr.diagnostics(bad)

    @unittest.skipUnless(shutil.which("gcc"), "needs host GCC")
    def test_relaxed_flags_invert_the_c99_errors(self):
        import portability
        relaxed = nr.relaxed_flags("gcc")
        self.assertTrue(relaxed)
        self.assertEqual({f.replace("-Wno-error=", "-Werror=") for f in relaxed}, set(portability.strict_flags("gcc")),
                         "GCC 14 makes these errors by default, so dropping -Werror= is not enough")

    def test_base_type(self):
        self.assertEqual(nr.base_type("const struct Actor *"), "Actor")
        self.assertEqual(nr.base_type("volatile Controller"), "Controller")


class SymbolTests(unittest.TestCase):
    def test_sdk_alias_by_address_and_context(self):
        temp, root = tree()
        with temp:
            table = nr.target_symbols(root)
        self.assertEqual(table["func_8008A3E0"]["kind"], "sdk", "inside osAiSetFrequency")
        self.assertEqual(table["context_save"]["kind"], "context")
        self.assertEqual(table["func_80001000"]["kind"], "target-code")
        self.assertEqual(table["g_data"]["kind"], "target-data")
        self.assertEqual((table["b_alias"]["kind"], table["b_alias"]["target"]), ("c-alias", "b_mul"))


class GraphTests(unittest.TestCase):
    def test_fixpoint_and_components(self):
        hard = {"a": set(), "b": {"x"}, "c": set(), "d": set(), "e": set()}
        deps = {"a": {"b"}, "b": set(), "c": {"d"}, "d": {"c"}, "e": {"a"}}
        self.assertEqual(nr.fixpoint(hard, deps), {"c", "d"})
        self.assertEqual(nr.fixpoint(hard, deps, {"x"}), {"a", "b", "c", "d", "e"})
        comps = nr.components(deps)
        self.assertEqual(comps[0], ["c", "d"])
        self.assertEqual(sorted(len(c) for c in comps), [1, 1, 1, 2])


@unittest.skipUnless(gcc_widths(), "needs host GCC with -m32 and -m64")
class MeasureTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.temp, cls.root = tree()
        cls.result = nr.measure(cls.root, "gcc", 2)
        cls.detail = cls.result["unit_detail"]

    @classmethod
    def tearDownClass(cls):
        cls.temp.cleanup()

    def unit(self, name, bits=64):
        rel = next(r for r in self.detail if Path(r).stem == name)
        return self.detail[rel]["widths"][str(bits)]

    def test_compile_levels(self):
        self.assertFalse(self.unit("d", 32)["compile_as_is"])
        self.assertTrue(self.unit("d", 32)["compile_host"])
        self.assertFalse(self.unit("e", 64)["compile_as_is"], "the target assertion rejects 64-bit hosts")
        self.assertTrue(self.unit("e", 64)["compile_host"])
        self.assertTrue(self.unit("e", 32)["compile_as_is"])
        self.assertEqual(self.unit("f")["host_errors"], ["c-strictness"])
        self.assertTrue(self.unit("f")["relaxed_object"])

    def test_link_levels(self):
        for bits in (32, 64):
            self.assertTrue(self.unit("a", bits)["link_closed"])
            self.assertTrue(self.unit("a", bits)["needs_data"])
            self.assertTrue(self.unit("a", bits)["linked"])
            self.assertFalse(self.unit("c", bits)["link_closed"])
            self.assertIn("target-code:func_80001000", self.unit("c", bits)["missing"])
            self.assertFalse(self.unit("f", bits)["link_closed"], "a relaxed object never counts")
            self.assertFalse(self.unit("h", bits)["link_closed"])
            self.assertFalse(self.unit("i", bits)["link_closed"], "blocked through the cycle")
        self.assertTrue(self.result["widths"]["64"]["link"]["ok"])

    def test_alias_resolves_to_the_c_definition(self):
        for bits in (32, 64):
            self.assertTrue(self.unit("k", bits)["link_closed"])
            self.assertTrue(self.unit("k", bits)["linked"])
            self.assertEqual(self.unit("k", bits)["closed_functions"], ["k_use"])
        self.assertEqual(self.result["widths"]["64"]["aliases_resolved"], 1)

    def test_function_granularity(self):
        for bits in (32, 64):
            j = self.unit("j", bits)
            self.assertFalse(j["link_closed"])
            self.assertEqual(j["closed_functions"], ["j_ok"])
            self.assertEqual(self.unit("a", bits)["closed_functions"], ["a_add"])
            self.assertEqual(self.unit("f", bits)["closed_functions"], [], "relaxed objects stay blocked")
            fl = self.result["widths"][str(bits)]["function_link"]
            self.assertTrue(fl["ok"], fl["errors"])
            self.assertEqual(fl["kept_functions"], fl["roots"])

    def test_core_scenarios_and_priorities(self):
        w = self.result["widths"]["64"]
        self.assertEqual(w["core"]["units"], 2)
        self.assertEqual(w["core"]["needs"], {"sdk": ["osRecvMesg"]})
        plans = {p["scenario"]: p["units"] for p in w["scenarios"]}
        self.assertEqual(plans["host platform layer (libultra, context switch)"], plans["current"] + 2)
        self.assertEqual(plans["C99 units compile (18 signature fixes)"], plans["current"] + 1)
        self.assertEqual(plans["everything above"], len(UNITS))
        top = {(p["symbol"], p["units"]) for p in w["priorities"][:2]}
        self.assertEqual(top, {("osRecvMesg", 2), ("func_80001000", 2)})

    def test_ladder_is_monotone_and_unverified(self):
        lad = self.result["summary"]["ladder"]
        for bits in ("32", "64"):
            self.assertLessEqual(lad[bits]["linked"]["units"], lad[bits]["link_closed"]["units"])
            self.assertLessEqual(lad[bits]["link_closed"]["units"], lad[bits]["compile_host"]["units"])
            self.assertEqual(lad[bits]["behavior_verified"]["units"], 0, "no fixtures in this tree")
        import tracker_data
        self.assertEqual(tuple(nr.COUNTS), tracker_data.NATIVE_COUNTS, "tracker and tool agree on the ledger")
        if self.result["layout_evidence"] == "measured":
            self.assertEqual(set(nr.history_row(self.result)), set(nr.COUNTS))
        else:
            # Without Clang the clean counts are unmeasured, so the tool refuses a ledger row.
            with self.assertRaises(ValueError):
                nr.history_row(self.result)

    @unittest.skipUnless(shutil.which("clang"), "needs clang for target layouts")
    def test_layout_hazard_only_where_the_record_is_used(self):
        self.assertIn("divergent-layout", self.unit("e", 64)["hazard_flags"])
        self.assertNotIn("divergent-layout", self.unit("e", 32)["hazard_flags"])
        self.assertNotIn("divergent-layout", self.unit("b", 64)["hazard_flags"],
                         "including the header is not a use")
        self.assertEqual(self.result["layouts"]["reference"], "target_clang")
        self.assertEqual(self.result["layout_evidence"], "measured")

    @unittest.skipUnless(shutil.which("clang"), "needs clang for target layouts")
    def test_offsetof_reads_the_queried_record(self):
        self.assertIn("divergent-layout", self.unit("l", 64)["hazard_flags"], "member after a pointer")
        self.assertNotIn("divergent-layout", self.unit("l", 32)["hazard_flags"])
        self.assertEqual(self.unit("m", 64)["hazard_flags"], [], "primitive-only control is clean")
        self.assertIn("layout-unmeasured", self.unit("n", 64)["hazard_flags"], "unresolvable record")
        self.assertIn("layout-unmeasured", self.unit("n", 32)["hazard_flags"])

    def test_without_layout_evidence_nothing_is_clean(self):
        result = nr.measure(self.root, "gcc", 2, link=False, lto=False, layouts=False)
        self.assertEqual(result["layout_evidence"], "unavailable")
        for bits in ("32", "64"):
            lad = result["summary"]["ladder"][bits]
            self.assertEqual(lad["compile_host_clean"]["units"], 0)
            self.assertEqual(lad["link_closed_clean"]["units"], 0)
            self.assertEqual(lad["function_link_closed_clean"]["functions"], 0)
            self.assertGreater(lad["link_closed"]["units"], 0, "plain link counts are still reported")
        self.assertTrue(all("layout-unmeasured" in d["widths"]["64"]["hazard_flags"]
                            for d in result["unit_detail"].values()))
        with self.assertRaises(ValueError):
            nr.history_row(result)


if __name__ == "__main__":
    unittest.main()
