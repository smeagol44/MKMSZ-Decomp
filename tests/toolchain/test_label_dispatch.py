"""Synthetic GCC 2.7.2 fixtures for the 80028F3C dispatch form. No game data."""
import re
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

import native
from dispatch_contract import ENTRY, INSTALL, CensusError, check, trace_immediate
import dispatch_contract
from label_dispatch import check_vector_object, compile_trial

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
SWITCH = """extern unsigned short sel;
extern void f(int);
void probe(void)
{
    unsigned short s = sel;
    sel = 0;
    switch (s) {
    case 0: f(0); return;
    case 1: f(1); return;
    case 2: f(2); return;
    case 3: f(3); return;
    case 4: f(4);
    }
}
"""


class DispatchFormTest(unittest.TestCase):
    """A switch always gets a bounds test and a .rdata vector; a label vector does not."""

    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)

    def compile(self, source):
        src = self.root / "probe.c"
        src.write_text(source)
        return src

    def test_computed_goto_is_unguarded_data_vector(self):
        obj = compile_trial(self.compile(GOTO), self.root / "goto", name="probe")
        text = (self.root / "goto" / "trial.s").read_text()
        self.assertNotRegex(text, r"\bsltu?i?\b")
        self.assertNotIn(".rodata", text)
        self.assertEqual(check_vector_object(obj), 5)

    def test_switch_has_guard_and_rodata(self):
        with self.assertRaisesRegex(SystemExit, "one .data object"):
            compile_trial(self.compile(SWITCH), self.root / "switch", name="probe")
        text = (self.root / "switch" / "trial.s").read_text()
        self.assertRegex(text, r"\bsltu\b")
        self.assertIn(".section\t.rodata", text)
        self.assertNotRegex(text, r"^\s*\.data\b")


LISTING = """\
    addiu       $16, $0, 0x16                  # 802EF5E0
    lui         $5, 0x8003                     # 802EF670
    addiu       $5, $5, -0x70C4                # 802EF674
    jal         0x80032CD4                     # 802EF680
    sh          $16, 0x6DC($4)                 # 802EF684
    lui         $5, 0x800A                     # 802EF690
    addiu       $5, $5, -0x630                 # 802EF694
    jal         0x8002B05C                     # 802EF698
    nop                                        # 802EF69C
"""


class ContractCensusTest(unittest.TestCase):
    def tree(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory()))
        (root / "src").mkdir()
        (root / "build").mkdir()
        (root / "src" / "a.c").write_text("void g(void) {}\n")
        (root / "build" / "overlay.s").write_text(LISTING)
        return root

    def test_fails_closed_without_complete_inputs(self):
        empty = Path(self.enterContext(tempfile.TemporaryDirectory()))
        with self.assertRaisesRegex(CensusError, "no C sources"):
            dispatch_contract.build(root=empty, units=("overlay",))
        root = self.tree()
        with self.assertRaisesRegex(CensusError, "missing listing"):
            dispatch_contract.build(root=root, units=("overlay", "global"))
        (root / "build" / "overlay.s").write_text(LISTING + "    sh $2, 0x6DC($4)\n")
        with self.assertRaisesRegex(CensusError, "unparsed line overlay.s:10"):
            dispatch_contract.build(root=root, units=("overlay",))
        (root / "build" / "overlay.s").write_text("overlay_x:\n")
        with self.assertRaisesRegex(CensusError, "holds no code"):
            dispatch_contract.build(root=root, units=("overlay",))

    def test_check_rejects_unscanned_report(self):
        empty = dict(c_stores=[], history_ids=[], c_maps=[], asm_stores=[], asm_maps=[], asm_history_ids=[])
        self.assertRegex(check(empty)[0], "incomplete scan")
        root = self.tree()
        (root / "build" / "global.s").write_text(LISTING.replace("sh          $16", "sw          $16"))
        report = dispatch_contract.build(root=root, units=("global",))
        self.assertTrue(any("80028F94 not found" in b for b in check(report)))

    def test_synthetic_tree(self):
        root = self.tree()
        (root / "src" / "a.c").write_text(
            "void g(Controller *c) { c->request = 0x16; c->request == 3;\n"
            "    input_handle_button_event(11, h, 0, 1);\n"
            "    actor_set_input_map(c->actor, (int)input_map_vertical_jump); }\n")
        report = dispatch_contract.build(root=root, units=("overlay",))
        self.assertEqual([s["value"] for s in report["c_stores"]], [0x16])
        self.assertEqual([i["value"] for i in report["history_ids"]], [11])
        self.assertEqual([m["address"] for m in report["c_maps"]], [0x8009FA00])
        store, = report["asm_stores"]
        self.assertEqual((store["value"], store["call"], store["entry"]), (0x16, INSTALL, ENTRY))
        self.assertEqual([m["address"] for m in report["asm_maps"]], [0x8009F9D0])
        self.assertEqual(check(report), [])
        report["c_stores"][0]["value"] = 25
        report["rom_maps"] = {"8009F9D0": [4, 25]}
        self.assertEqual(len(check(report)), 2)

    def test_trace_stops_at_non_immediate_write(self):
        block = [(0, "addiu", ["$16", "$0", "0x16"]), (4, "lw", ["$16", "0x0($2)"])]
        self.assertIsNone(trace_immediate(block, "$16"))
        self.assertEqual(trace_immediate(block[:1], "$16"), 0x16)


if __name__ == "__main__":
    unittest.main()
