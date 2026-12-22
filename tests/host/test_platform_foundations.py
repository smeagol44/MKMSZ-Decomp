"""Delta X: host ABI matrix, compatibility layer, division helpers, host profile v3 and record accessors.

Media-free. Synthetic inputs for the logic, and the real compatibility layer on
the host compiler where one is installed.
"""

import json
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
import unittest

import host_abi
import host_declarations as hd
import platform_foundations as pf
import target_arith as ta
import target_records as tr

ROOT = Path(__file__).resolve().parents[2]
HAVE_GCC = shutil.which("gcc") is not None
HAVE_CLANG = shutil.which("clang") is not None


def assemble(*words):
    return list(words)


class DivisionContract(unittest.TestCase):
    def test_signed_folds_the_sign(self):
        self.assertEqual(ta.model_signed(-7, 2), (-3) & ta.MASK64)
        self.assertEqual(ta.model_signed(7, -2), (-3) & ta.MASK64)
        self.assertEqual(ta.model_signed(-7, -2), 3)

    def test_int64_min_by_minus_one_does_not_trap(self):
        self.assertEqual(ta.model_signed(1 << 63, ta.MASK64), 1 << 63)

    def test_zero_divisor_traps_with_break_7(self):
        with self.assertRaises(ta.Trap) as t:
            ta.model_unsigned(5, 0)
        self.assertEqual(t.exception.code, 7)
        self.assertEqual(ta.outcome(ta.model_signed, 5, 0), "break 7")

    def test_inexact_only_for_wide_exact_power_multiples(self):
        d = 0x1_E2016DAF
        self.assertEqual(ta.model_unsigned(d << 1, d), 1)
        self.assertEqual(ta.model_unsigned(d << 5, d), 31)
        self.assertEqual(ta.model_unsigned((d << 5) + 1, d), 32)
        self.assertEqual(ta.model_unsigned((d << 3) * 3, d), 24)      # not a power of two
        self.assertEqual(ta.model_unsigned(0xFFFF_FFFF << 4, 0xFFFF_FFFF), 16)   # divisor below 2^32
        self.assertEqual(ta.model_unsigned(d, d), 1)

    def test_vectors_and_digest_are_stable(self):
        pairs = ta.vectors()
        self.assertEqual(len(pairs), len(ta.vectors()))
        self.assertEqual(ta.digest(ta.model_signed, pairs), ta.digest(ta.model_signed, ta.vectors()))
        self.assertIn((1 << 63, 1 << 32), pairs)


class Interpreter(unittest.TestCase):
    """The ROM interpreter on hand-written routines, so it is checked without a ROM."""

    def run_code(self, words, args):
        return ta.run(words, ta.CODE_START, ta.CODE_START, args)

    def test_divu_and_delay_slot(self):
        # divu a0, a1; mflo v0; jr ra; mfhi v1 (in the delay slot)
        code = [0x0085001B, 0x00001012, 0x03E00008, 0x00001810]
        v0, v1, _ = self.run_code(code, (100, 7, 0, 0))
        self.assertEqual((v0, v1), (14, 2))

    def test_break_raises_trap(self):
        code = [0x0007000D]   # break 7
        with self.assertRaises(ta.Trap) as t:
            self.run_code(code, (0, 0, 0, 0))
        self.assertEqual(t.exception.code, 7)

    def test_unknown_instruction_fails_closed(self):
        with self.assertRaises(ta.Unsupported):
            self.run_code([0xFC000000], (0, 0, 0, 0))   # sd: not decoded

    def test_branch_not_taken_skips_delay_slot_semantics(self):
        # bne a0, zero, +2; addiu v0, zero, 5 (delay slot, always runs); addiu v0, v0, 1; jr ra; nop
        code = [0x14800002, 0x24020005, 0x24420001, 0x03E00008, 0x00000000]
        self.assertEqual(self.run_code(code, (0, 0, 0, 0))[0], 6)
        self.assertEqual(self.run_code(code, (1, 0, 0, 0))[0], 5 + 0)   # taken: lands on jr ra


@unittest.skipUnless(HAVE_GCC, "needs gcc")
class CompatibilityLayer(unittest.TestCase):
    def test_hosted_layer_matches_every_oracle(self):
        r = pf.measure(["gcc-m64"])
        c = r["configs"]["gcc-m64"]
        self.assertTrue(r["passed"], json.dumps(c, indent=1)[:1500])
        self.assertEqual(c["compat"]["oracle_agree"], c["compat"]["oracle_lines"])
        self.assertEqual(c["compat"]["format_agree"], c["compat"]["format_cases"])
        self.assertTrue(c["compat"]["fail_closed"])
        self.assertEqual(c["production"]["oracle_agree"], c["production"]["oracle_lines"])

    def test_oracle_detects_a_wrong_line(self):
        oracle = pf.compat_oracle(64)
        lines = list(oracle)
        lines[-1] = "layout boundary_records_wrong 3"
        self.assertEqual(pf.compare(lines, oracle)[1], [])      # nonzero is what a 64-bit host must print
        lines[8] = "mesg results 0 0 0 0 -1 -1"
        self.assertEqual(len(pf.compare(lines, oracle)[1]), 1)

    def test_ai_frequency_follows_libultra(self):
        self.assertEqual(pf.ai_frequency(32000), 48681812 // 1521)
        self.assertEqual(pf.ai_frequency(1000000), -1)

    def test_services_table_names_compat_symbols(self):
        text = (ROOT / "experiments/delta10/compat/compat.h").read_text()
        for key, row in pf.services().items():
            self.assertIn(f" {row['symbol']}(", text.replace("*", " "), key)
        self.assertEqual(pf.services()["global:8008E880"]["symbol"], "compat_sprintf")


class AbiMatrix(unittest.TestCase):
    def test_keep_layout_profile_keeps_assertions(self):
        src = 'register int x __asm__("$16");\ntypedef char check_actor[sizeof(Actor) == 0x1C8 ? 1 : -1];\n'
        out, n = host_abi.keep_layout_profile(src)
        self.assertIn("check_actor", out)
        self.assertNotIn("$16", out)
        self.assertEqual(n, 1)
        self.assertEqual(out.count("\n"), src.count("\n"))

    def test_placeholders_follow_symbol_kind(self):
        text = host_abi.placeholder_source({"f": "platform", "d": "target-data", "g": "target-data"},
                                           {"g": "FUNCTION"})
        self.assertIn("void f(void)", text)
        self.assertIn("char d[16];", text)
        self.assertIn("void g(void)", text)

    def test_every_abi_has_a_layout_probe(self):
        for a in host_abi.ABIS:
            self.assertEqual(a.layout[0], "-target")
            self.assertIn(a.link, ("elf", "coff", "wasm", ""))

    @unittest.skipUnless(HAVE_CLANG and shutil.which("wasm-ld") and shutil.which("llvm-readobj"), "needs clang and lld")
    def test_wasm_kinds_reads_undefined_symbols(self):
        with tempfile.TemporaryDirectory() as t:
            src, obj = Path(t) / "w.c", Path(t) / "w.o"
            src.write_text("extern int d; extern void f(void); int g(void) { f(); return d; }\n")
            subprocess.run(["clang", "--target=wasm32-unknown-unknown", "-c", str(src), "-o", str(obj)], check=True)
            self.assertEqual(host_abi.wasm_kinds(obj), {"f": "FUNCTION", "d": "DATA"})


class ProfileV3(unittest.TestCase):
    def decl(self, name, canon, raw=None, **kw):
        d = dict(name=name, kind="function", raw=raw or canon, canon=canon, defined=False, implicit=False,
                 file="a.c", macro=False, begin=0, end=10, variadic="..." in canon, scope="file", params=["x"])
        d.update(kw)
        return d

    def plan(self, decls, definitions, platform=None):
        return hd.plan(decls, definitions, platform or {}, None)

    def test_narrow_return_takes_the_definition_and_keeps_parameters(self):
        rw, _ = self.plan([self.decl("f", "int (short)")], {"f": ("unsigned short", ["int"], False, "b.c")})
        self.assertEqual(next(iter(rw.values()))["text"], "unsigned short f(short)")

    def test_ignored_return(self):
        rw, _ = self.plan([self.decl("f", "void (int)")], {"f": ("int", ["int"], False, "b.c")})
        self.assertEqual(next(iter(rw.values()))["text"], "int f(int)")

    def test_arity_is_left_alone(self):
        rw, why = self.plan([self.decl("f", "void (int, int)")], {"f": ("void", ["int", "int", "int"], False, "b.c")})
        self.assertFalse(rw)
        self.assertIn("arity differs", why["f"])

    def test_k_and_r_with_narrow_parameters_is_left_alone(self):
        rw, why = self.plan([self.decl("f", "int ()", params=[])], {"f": ("int", ["short"], False, "b.c")})
        self.assertFalse(rw)
        rw, _ = self.plan([self.decl("f", "int ()", params=[])], {"f": ("int", ["int", "char *"], False, "b.c")})
        self.assertEqual(next(iter(rw.values()))["text"], "int f(int, void *)")

    def test_fixed_list_becomes_variadic(self):
        rw, _ = self.plan([self.decl("p", "void (char *, char *, int)")], {}, {"p": ("int", ["void *", "void *"], True)})
        self.assertEqual(next(iter(rw.values()))["text"], "int p(char *, char *, ...)")

    def test_float_against_int_is_left_alone(self):
        rw, why = self.plan([self.decl("f", "int (void)")], {"f": ("float", [], False, "b.c")})
        self.assertFalse(rw)

    def test_apply_rebuilds_a_grouped_statement_and_keeps_lines(self):
        with tempfile.TemporaryDirectory() as t:
            tree = Path(t)
            text = "extern int a(int),\n    b(void);\nint z;\n"
            (tree / "u.c").write_text(text)
            begin = 0
            decls = [dict(name="a", kind="function", raw="int (int)", begin=begin, end=text.index(")") + 1),
                     dict(name="b", kind="function", raw="int (void)", begin=begin, end=text.index("(void)") + 6)]
            rw = {("u.c", begin, "b"): dict(name="b", end=decls[1]["end"], text="unsigned short b(void)")}
            changed, skipped = hd.apply(tree, {"u.c": decls}, rw)
            out = (tree / "u.c").read_text()
            self.assertEqual(out.count("\n"), text.count("\n"))
            self.assertIn("extern int a(int); extern unsigned short b(void)", out)
            self.assertTrue(out.rstrip().endswith("int z;"))


class Records(unittest.TestCase):
    def test_classify(self):
        self.assertEqual(tr.classify("unsigned short", {})["size"], 2)
        self.assertEqual(tr.classify("struct Actor *", {})["kind"], "pointer")
        self.assertEqual(tr.classify("void (*[19])(struct T *)", {})["count"], 19)
        a = tr.classify("short[2][3]", {})
        self.assertEqual((a["size"], a["count"], a["array"]), (2, 6, True))
        self.assertEqual(tr.classify("struct Inner", {})["kind"], "record")

    def synthetic(self):
        members = [dict(name="next", offset=0, type="struct S *", bitfield=False),
                   dict(name="x", offset=4, type="short", bitfield=False),
                   dict(name="big", offset=8, type="long long", bitfield=False),
                   dict(name="flags", offset=16, type="unsigned int", bitfield=True)]
        for m in members:
            m.update(tr.classify(m["type"], {}))
        return {"S": dict(record="struct S", header="s.h", size=24, align=8, members=members)}

    def test_generated_header_and_portable_digest(self):
        recs = self.synthetic()
        header, counts = tr.generate(recs)
        self.assertIn("#define TR_S_x 4u", header)
        self.assertIn("tr_S_next(TargetImage *img, TargetAddr a)", header)
        self.assertEqual(counts["bitfield"], 1)
        if not HAVE_GCC:
            return
        with tempfile.TemporaryDirectory() as t:
            work = Path(t)
            (work / "target_records.h").write_text(header)
            (work / "p.c").write_text(tr.portable_program(recs))
            exe = work / "p"
            subprocess.run(["gcc", "-m64", "-DDELTA10_HOSTED", "-fno-builtin", f"-I{ROOT / 'experiments/delta10'}",
                            f"-I{work}", str(work / "p.c"), "-o", str(exe)], check=True)
            lines = subprocess.run([str(exe)], capture_output=True, text=True, check=True).stdout.splitlines()
            members, digest = tr.portable_oracle(recs)
            self.assertEqual(lines, [f"records members {members}", f"records digest {digest:016x}"])

    def test_image_faults_never_touch_memory(self):
        if not HAVE_GCC:
            self.skipTest("needs gcc")
        with tempfile.TemporaryDirectory() as t:
            src = Path(t) / "f.c"
            src.write_text('#include "run.h"\n#include "target_image.h"\nstatic uint8_t m[8];\n'
                           'int delta10_main(void) { TargetImage i = { m, 0x80000000u, 8, 1, 0 };\n'
                           ' ti_store(&i, 0x80000006u, 4, 0xFFFFFFFF); ti_store(&i, 0x80000000u, 4, 0x11223344);\n'
                           ' line_i("faults", i.faults); line_i("b0", m[0]); line_i("b6", m[6]);\n'
                           ' line_x("read", ti_load(&i, 0x80000000u, 4)); line_x("past", ti_load(&i, 0x80000008u, 1)); return 0; }\n')
            exe = Path(t) / "f"
            subprocess.run(["gcc", "-DDELTA10_HOSTED", f"-I{ROOT / 'experiments/delta10'}", str(src), "-o", str(exe)],
                           check=True)
            out = subprocess.run([str(exe)], capture_output=True, text=True, check=True).stdout.splitlines()
            self.assertEqual(out, ["faults 1", "b0 17", "b6 0", "read 0000000011223344", "past 0000000000000000"])


def complete_measurement():
    """A synthetic measurement with every part present, for the ledger-row gate."""
    import copy
    units = 10
    names = ["gcc-m32", "gcc-m32-align-double", "gcc-x32", "gcc-m64", "windows-i686-mingw", "windows-i686-msvc",
             "windows-x86_64", "linux-armv7", "linux-aarch64", "macos-arm64", "wasm32"]
    link = dict(ok=True, objects=units, duplicate_definitions=[], implemented_symbols=40,
                placeholders_by_class={"platform": 27})
    abis = {n: dict(available=True, compiled=units) for n in names}
    for n in pf.REQUIRED_LINKS:
        abis[n]["link"] = dict(link)
    abis["gcc-m32-align-double"]["link_compat"] = dict(link)
    moved = {"gcc-m64": 9, "windows-i686-msvc": 3, "windows-x86_64": 9, "linux-aarch64": 9, "macos-arm64": 9}
    layouts = {n: dict(moved=moved.get(n, 0), alignment_only=2 if n == "gcc-m32" else 0) for n in names}
    evidence = {t: dict(ast_failed=0, hazards={"32": 5, "64": 6}, lto_32=3, lto_32_linked=True, lto_32_objects=units,
                        wasm=dict(ok=True, objects=units, c_signature_mismatches=["f"])) for t in ("v2", "v3")}
    run_entry = dict(compat=dict(built=True, ran=True, oracle_agree=33, oracle_lines=33, format_agree=10, format_cases=10),
                     production=dict(built=True, ran=True, oracle_agree=465, oracle_lines=465))
    configs = {n: copy.deepcopy(run_entry) for n in pf.CERTIFIED}
    configs["gcc-x32"] = dict(compat=dict(built=True, ran=False), production=dict(built=True, ran=False))
    execution = dict(passed=True, reference=dict(available=True, cases=10), configs=configs,
                     cross_abi={c: dict(configs=list(pf.CERTIFIED), identical=True) for c in ("compat", "production")})
    execution["missing"] = pf.completeness(execution, list(pf.CONFIGS))
    execution["complete"] = not execution["missing"]
    closed = dict(nothing=dict(functions=1), layer=dict(functions=2, bytes=8), ceiling=dict(functions=3))
    return dict(units=units, exact_functions=20, host_abi=dict(abis=abis, layouts=dict(abis=layouts)),
                declarations=dict(units=units, ast_failed=[], rewritten=4, evidence=evidence),
                records=dict(passed=True, records=5, members=50, native={"gcc-m32-align-double": dict(members=40)}),
                execution=execution, services=dict(keys=41, closed=closed),
                arith=dict(inputs=13187, inexact_unsigned=1436))


class LedgerRow(unittest.TestCase):
    def test_partial_measurements_are_refused(self):
        with self.assertRaises((ValueError, KeyError)):
            pf.history_row(dict(host_abi=dict(abis={"wasm32": dict(available=False)},
                                             layouts=dict(abis={"wasm32": dict(moved=0)}))))

    def test_complete_measurement_gives_a_row(self):
        row = pf.history_row(complete_measurement())
        self.assertEqual(set(row), set(pf.COUNTS))
        self.assertEqual(row["abis_target_layout"], 6)     # size and member offsets as o32
        self.assertEqual(row["abis_strict_layout"], 5)     # and the same alignment
        self.assertEqual(row["exec_configs"], len(pf.CERTIFIED))

    def test_incomplete_measurements_give_no_row(self):
        """Negative controls: each missing or failed part alone refuses the row."""
        def wasm_failed(r):
            for t in ("v2", "v3"):
                r["declarations"]["evidence"][t]["wasm"] = dict(ok=False, objects=0, c_signature_mismatches=[])

        def intake_failed(r):
            r["declarations"]["ast_failed"] = ["src/n64/a.c"]

        def lto_missing(r):
            del r["declarations"]["evidence"]["v3"]["lto_32"]

        def lto_failed(r):
            r["declarations"]["evidence"]["v2"]["lto_32_linked"] = False

        def lto_partial(r):
            r["declarations"]["evidence"]["v2"]["lto_32_objects"] = 3

        def wasm_partial(r):
            r["declarations"]["evidence"]["v3"]["wasm"]["objects"] = 9

        def profile_missing(r):
            del r["declarations"]["evidence"]["v3"]

        def compat_only(r):
            for n in pf.CERTIFIED:
                r["execution"]["configs"][n]["production"] = dict(built=True, ran=False)
            r["execution"]["missing"] = pf.completeness(r["execution"], list(pf.CONFIGS))
            r["execution"]["complete"] = not r["execution"]["missing"]

        def hosted_pair_only(r):
            for n in pf.CERTIFIED:
                if n != "gcc-m64":
                    r["execution"]["configs"][n] = dict(compat=dict(built=False), production=dict(built=False))
            r["execution"]["cross_abi"] = {c: dict(configs=["gcc-m64"], identical=True) for c in ("compat", "production")}
            r["execution"]["missing"] = pf.completeness(r["execution"], list(pf.CONFIGS))
            r["execution"]["complete"] = not r["execution"]["missing"]

        def no_reference(r):
            r["execution"]["reference"] = dict(available=False, cases=0)
            r["execution"]["missing"] = pf.completeness(r["execution"], list(pf.CONFIGS))
            r["execution"]["complete"] = not r["execution"]["missing"]

        def cross_link_failed(r):
            r["host_abi"]["abis"]["windows-i686-msvc"]["link"]["ok"] = False

        def cross_link_missing(r):
            del r["host_abi"]["abis"]["linux-armv7"]["link"]

        def compat_link_duplicated(r):
            r["host_abi"]["abis"]["gcc-m32-align-double"]["link_compat"]["duplicate_definitions"] = ["osRecvMesg"]

        for broken in (wasm_failed, intake_failed, lto_missing, lto_failed, lto_partial, wasm_partial, profile_missing,
                       compat_only, hosted_pair_only, no_reference, cross_link_failed, cross_link_missing,
                       compat_link_duplicated):
            with self.subTest(broken.__name__):
                r = complete_measurement()
                broken(r)
                self.assertTrue(pf.row_problems(r))
                with self.assertRaises(ValueError):
                    pf.history_row(r)

    def test_partial_execution_is_labelled(self):
        r = complete_measurement()["execution"]
        r["configs"] = {"gcc-m64": r["configs"]["gcc-m64"]}
        r["cross_abi"] = {c: dict(configs=["gcc-m64"], identical=True) for c in ("compat", "production")}
        r.update(services=41, arith_inputs=13187)
        r["missing"] = pf.completeness(r, ["gcc-m64"])
        r["complete"] = False
        self.assertTrue(r["missing"])
        self.assertIn("PARTIAL", pf.report(r)[-1])

    def test_ledger_rows_have_every_field(self):
        for r in pf.read_history():
            self.assertEqual(list(r), pf.FIELDS)
            self.assertLessEqual(int(r["closed_none_64"]), int(r["closed_compat_64"]))
            self.assertLessEqual(int(r["closed_compat_64"]), int(r["closed_ceiling_64"]))
            self.assertLessEqual(int(r["decl_hazard_v3_64"]), int(r["decl_hazard_v2_64"]))
            self.assertLessEqual(int(r["wasm_mismatch_v3"]), int(r["wasm_mismatch_v2"]))
            self.assertLessEqual(int(r["abis_strict_layout"]), int(r["abis_target_layout"]))


if __name__ == "__main__":
    unittest.main()
