"""Delta VI: synthetic native fixtures, their oracles and the configuration runner."""

import shutil
import struct
import tempfile
import unittest
from pathlib import Path

import delta6
import delta6_oracles as o


class OracleTests(unittest.TestCase):
    def test_established_models_load_without_their_imports(self):
        sig = o.sigma_model()
        r = sig["RandomModel"](0x1234, 0xFEDC)
        self.assertEqual(r.c, -453573 & 0xFFFF)   # 4660 * -292 / 3, truncated toward zero
        pm = o.prism_model()
        woken, waits = pm["model_dispatch"]([1, 5, -32768], [0, 0, 0], 2, 0, [7, 7, 7])
        self.assertEqual(woken, [0])                  # -32768 - 3 wraps to 32765 and sleeps on
        self.assertEqual(waits, [7, 2, 32765])

    def test_established_rejects_missing_names(self):
        with self.assertRaises(KeyError):
            o.established("tools/sigma_engine.py", ["no_such_model"])

    def test_mips_division_rules(self):
        line = o._mips(0x80000000, 0xFFFFFFFF).split()
        self.assertEqual(line[12:14], ["80000000", "00000000"])   # INT_MIN / -1 wraps, no trap
        self.assertEqual(o._mips(7, 0).split()[12:16], ["fault"] * 4)
        q, r = o._mips(0xFFFFFFF9, 2).split()[12:14]               # -7 / 2
        self.assertEqual((o.s32(int(q, 16)), o.s32(int(r, 16))), (-3, -1))

    def test_vector_root_is_the_documented_estimate(self):
        self.assertEqual([o.vector_root(v) for v in (1, 2, 4, 9, 100)], ["1", "1", "2", "4", "11"])
        self.assertEqual(o.vector_root(0x7FFFFFFF), "52164")      # sixteen steps do not converge

    def test_candidate_is_a_permutation_and_seed_sensitive(self):
        a = o.candidate(o.P_DOMAIN, "x", 0, 16)
        self.assertEqual(sorted(a), list(range(16)))
        self.assertNotEqual(a, o.candidate(o.P_DOMAIN, "y", 0, 16))
        self.assertNotEqual(a, o.candidate(o.P_DOMAIN, "x", 1, 16))

    def test_solver_reaches_a_fixed_point(self):
        reached, tokens, upgrades, passes, _ = o.solve(list(range(16)))
        self.assertEqual(len(reached), 16)
        self.assertEqual(tokens & 7, 7)
        self.assertEqual(upgrades, 2)
        self.assertGreater(passes, 1)

    def test_contract_detects_reuse_and_address_model_does_not(self):
        r1 = {line.split()[1]: line for line in o._addr_world("r1", "address")}
        r2 = {line.split()[1]: line for line in o._addr_world("r2", "contract")}
        self.assertEqual(r1["alias_undetected"], "r1 alias_undetected 1")
        self.assertEqual(r2["alias_undetected"], "r2 alias_undetected 0")
        self.assertIn("stale=1", r2["faults"])

    def test_image_is_big_endian(self):
        img = o.addr_image()
        self.assertEqual(struct.unpack_from(">I", img, 0)[0], o.A_BASE + o.A_SLOTS[0])

    def test_simulation_trace_is_independent_of_presentation_rate(self):
        lines = o.timing(64)[1:]
        traces = {line.split()[line.split().index("trace") + 1] for line in lines}
        self.assertEqual(len(traces), 1)
        latched = {line.split()[line.split().index("frame_latched") + 1] for line in lines}
        self.assertGreater(len(latched), 1)

    def test_float_accumulator_drifts_under_ieee(self):
        self.assertEqual(o.float_ticks(144, False), 299)
        self.assertEqual(o.float_ticks(75, True), 299)
        self.assertEqual(o.float_ticks(60, False), 300)

    def test_production_units_exist(self):
        for unit in o.PRODUCTION_UNITS:
            self.assertTrue((o.ROOT / unit).exists(), unit)


@unittest.skipUnless(shutil.which("gcc"), "host gcc not available")
class RunnerTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.tmp = Path(self.temp.name)

    def tearDown(self):
        self.temp.cleanup()

    def test_strict_fixtures_match_their_oracles(self):
        for fixture, (_, _, strict, _) in delta6.FIXTURE_SET.items():
            if not strict:
                continue
            with self.subTest(fixture=fixture):
                rec, _ = delta6.build_and_run(fixture, "gcc-m64-O2", self.tmp)
                self.assertTrue(rec["execute"], rec.get("error"))
                self.assertTrue(rec["behavior"], rec.get("first"))

    def test_mutants_are_caught(self):
        for fixture, define, _ in delta6.MUTANTS:
            with self.subTest(define=define):
                rec, _ = delta6.build_and_run(fixture, "gcc-m64-O2", self.tmp, (define,))
                self.assertIs(rec["behavior"], False)

    def test_address_misuse_is_rejected(self):
        rows = delta6.misuse(self.tmp)
        gcc = {k: v for k, v in rows.items() if k.startswith("gcc:")}
        self.assertEqual(len(gcc), len(delta6.MISUSE_CASES))
        self.assertTrue(all(not v["struct_compiles"] and v["plain_compiles"] for v in gcc.values()))


if __name__ == "__main__":
    unittest.main()
