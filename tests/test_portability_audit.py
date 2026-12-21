"""Delta IV: root causes, target layout probes and synthetic portability fixtures."""

import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

from portability import profile, strict_flags
import portability_audit as pa
import layout_probe as lp
import portability_experiments as px

CC1 = Path(os.getenv("MK_GCC", ".toolchain")) / "cc1"


def tree(files):
    temp = tempfile.TemporaryDirectory()
    root = Path(temp.name)
    (root / "src").mkdir()
    for name, text in files.items():
        (root / "src" / name).write_text(text)
    return temp, root


HEADER = """typedef unsigned int u32;
typedef struct Node { struct Node *next; short kind; long long pair; } Node;
typedef struct { u32 word; short half; } Plain;
typedef char check_node[sizeof(Node) == 0x10 ? 1 : -1];
#define WORD_AT(base, off) (*(u32 *)((u32)(base) + (off)))
extern int arena_alloc(int);
"""


class AuditTests(unittest.TestCase):
    def test_blank_keeps_columns(self):
        text = 'a = "x/*y"; /* c\nd */ b; // e\nc'
        out = pa.blank(text)
        self.assertEqual(len(out), len(text))
        self.assertEqual(out.split("\n")[0][:11], 'a = "    ";')
        self.assertNotIn("e", out.split("\n")[1])
        self.assertEqual(out.split("\n")[2], "c")

    def test_function_spans_skip_initializers(self):
        text = "int t[] = { 1 };\nstatic int f(int a)\n{\n  if (a) { return 1; }\n  return 0;\n}\n" \
               "struct S { int x; };\nvoid g(void) { }\n"
        self.assertEqual(pa.functions(text), [("f", 3, 6), ("g", 8, 8)])
        macro = "#define STEP { \\\n  x++; \\\n}\nvoid h(int x) { STEP }\n"
        self.assertEqual(pa.functions(macro), [("h", 4, 4)])

    def test_operand_roots(self):
        self.assertEqual(pa.operand_root("int-to-pointer", "x = (char *)arena_alloc(4);", 5), "call:arena_alloc")
        self.assertEqual(pa.operand_root("int-to-pointer", "x = (Node *)c->args[2];", 5), "stored-word:args")
        self.assertEqual(pa.operand_root("int-to-pointer", "x = (Node *)0x80001000;", 5), "literal:kseg0")
        self.assertEqual(pa.operand_root("pointer-to-int", "c->args[4] = (u32)p;", 14), "store:argument-word")
        self.assertEqual(pa.operand_root("pointer-to-int", "f((int)&g);", 3), "operand:object-address")
        self.assertEqual(pa.operand_root("pointer-to-int", "f((int)func_80012345, 1);", 3),
                         "operand:function-address")

    def test_header_assertion_is_one_root_for_every_unit(self):
        temp, root = tree({
            "node.h": HEADER,
            "a.c": '#include "node.h"\nint a(Node *n) { return n->kind; }\n',
            "b.c": '#include "node.h"\nchar *b(void) { return (char *)arena_alloc(8); }\n'
                   'u32 c(Node *n) { return WORD_AT(n, 4) + (u32)n; }\n',
        })
        with temp:
            units = sorted((root / "src").glob("*.c"))
            old = os.getcwd()
            os.chdir(root)
            try:
                rel = [u.relative_to(root) for u in units]
                probe = {str(b): profile("gcc", b, rel) for b in (32, 64)}
                result = pa.audit(probe, Path("."))
            finally:
                os.chdir(old)
        p32, p64 = result["profiles"]["32"], result["profiles"]["64"]
        self.assertEqual(p32["rejected"], 0)
        self.assertEqual(p64["rejected"], 2)
        self.assertEqual(p64["rejected_by_root"], {"layout-assertion:src/node.h:check_node": 2})
        self.assertEqual(p64["combinations"], [dict(roots=["layout-assertion:src/node.h:check_node"], units=2)])
        roots = {(r["sub"], r["root"]) for r in p64["roots"]}
        self.assertIn(("int-to-pointer", "call:arena_alloc"), roots)
        self.assertIn(("pointer-to-int", "macro:WORD_AT"), roots)
        self.assertIn(("pointer-to-int", "operand:pointer-value"), roots)
        self.assertEqual({k: v["units"] for k, v in result["tiers"].items()}, {"layout-only": 1, "other": 1})
        self.assertEqual(result["tiers"]["layout-only"]["names"], ["a"])

    def test_object_stage_sees_register_bindings(self):
        temp, root = tree({"r.c": 'int f(void) { register int x asm("$16") = 1; return x; }\n'})
        with temp:
            o = pa.objects("gcc", 64, [root / "src/r.c"], strict_flags("gcc"), jobs=1)
            deps, _ = pa.dependencies(root, {})
        self.assertEqual((o["rejected"], o["categories"]), (1, {"register-binding": 1}))
        self.assertEqual(deps["register-binding"]["sites"], 1)


class LayoutTests(unittest.TestCase):
    def test_assertion_bounds_are_neutralized_in_place(self):
        text = "typedef char check_x[sizeof(int) == 4 &&\n  sizeof(short) == 2 ? 1 : -1];\nint y;"
        self.assertEqual(lp.neutralize(text), "typedef char check_x[1\n];\nint y;")

    def test_host_and_target_layouts(self):
        temp, root = tree({"node.h": HEADER, "a.c": '#include "node.h"\n'})
        with temp:
            target = CC1.resolve() if CC1.is_file() else None
            result = lp.probe(root, target)
        node, plain = result["types"]["Node"], result["types"]["Plain"]
        self.assertTrue(node["pointer"])
        self.assertEqual(node["pointer_members"], ["next"])
        self.assertEqual(node["m64_first_difference"], "kind")
        self.assertIsNone(plain["m64_first_difference"])
        self.assertEqual(result["summary"]["assertions"]["m64_fails_ungated"], 1)
        if target is None:
            self.skipTest("pinned cc1 not installed: target layout not compared")
        # o32 aligns long long at 8; i386 at 4.
        self.assertEqual((node["target"]["size"], node["target"]["offsets"]), (16, [0, 4, 8]))
        self.assertEqual((node["m32"]["size"], node["m32"]["offsets"]), (16, [0, 4, 8]))
        self.assertEqual((node["target"]["align"], node["m32"]["align"]), (8, 4))
        self.assertEqual(node["m32_first_difference"], "<alignment>")
        self.assertEqual(result["summary"]["assertions"]["reference_agrees"], 1)


@unittest.skipUnless(shutil.which("gcc"), "host GCC required")
class ExperimentTests(unittest.TestCase):
    def test_oracle_decodes_the_image_independently(self):
        lines = px.oracle(px.image(), 64)
        self.assertIn("explicit_faults 1", lines)
        self.assertIn("shift 33 2468ACF2 -37283", lines)

    def test_fixture_matches_oracle_and_controls_fail(self):
        ubsan = subprocess.run(["gcc", *px.SANITIZE, "-x", "c", "-", "-o", os.devnull],
                               input="int main(void){return 0;}", capture_output=True, text=True)
        if ubsan.returncode:
            self.skipTest("UBSan runtime unavailable")
        result = px.experiments()
        p = result["profiles"]["64"]
        self.assertTrue(p["ran"])
        self.assertEqual((p["mismatches"], p["exit"], p["sanitizer"]), ([], 0, ""))
        self.assertTrue(result["control"]["detected"])
        self.assertTrue(all(h["reproduced"] for h in result["hazards"].values()))
        s = result["scenarios"]
        self.assertTrue(s["explicit model and decoded host records agree"])
        self.assertFalse(s["native overlay byte order matches"])
        self.assertFalse(s["host bit-field overlay matches target"])


if __name__ == "__main__":
    unittest.main()
