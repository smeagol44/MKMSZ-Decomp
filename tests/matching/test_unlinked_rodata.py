"""Synthetic GCC switch trials. No ROM or saved trial artifacts required."""

import re
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from elftools.elf.elffile import ELFFile

import native
from unlinked_rodata import trial_table


SOURCE = """
unsigned probe(unsigned n, unsigned x)
{
    switch (n) {
    case 0: case 3: return x * 3;
    case 1: return x + 9;
    case 2: return x >> 1;
    case 4: return x - 5;
    case 5: return x ^ 1;
    case 6: return x & 7;
    case 7: return -x;
    default: return 0;
    }
}
"""
PC = 0x80108000
# Pinned GCC 2.7.2 -O2 case offsets, including the repeated destination.
TARGETS = tuple(PC + i for i in (0x20, 0x2C, 0x34, 0x20, 0x3C, 0x44, 0x4C, 0x54))


class TrialTableTests(unittest.TestCase):
    def setUp(self):
        out = Path(self.enterContext(tempfile.TemporaryDirectory()))
        self.enterContext(patch.object(native, "OUT", out))
        self.stem = out / "probe"
        src = out / "trial.c"
        src.write_text(SOURCE)
        with self.assertRaisesRegex(ValueError, "requires a data placement rule"):
            dict(native.compile_unit("trial", "-O2", src))
        self.asm = (out / "trial.s").read_text()

    def link(self, asm, symbols=""):
        text = native.link("probe", asm, PC, symbols, "-O2")
        with self.stem.with_suffix(".elf").open("rb") as f:
            ro = ELFFile(f).get_section_by_name(".rodata")
            return text, ro["sh_addr"], ro.data()

    def test_ordered_targets(self):
        linked = self.link(self.asm)
        self.assertEqual(trial_table(self.stem, TARGETS), linked[1])
        with self.assertRaisesRegex(ValueError, "ordered destinations"):
            trial_table(self.stem, TARGETS[::-1])

    def test_identical_linked_bytes_need_relocation_evidence(self):
        linked = self.link(self.asm)
        slot = r"\.word\s+\.L\d+"
        literal = re.sub(slot, f".word 0x{TARGETS[0]:X}", self.asm, count=1)
        external = re.sub(slot, ".word alias", self.asm, count=1)
        fixed_base = re.sub(r"\.L\d+\(\$2\)", f"0x{linked[1]:X}($2)", self.asm, count=1)
        for asm, symbols, reason in (
            (literal, "", "one relocation per slot"),
            (external, f"alias = 0x{TARGETS[0]:X};\n", "slot does not relocate"),
            (fixed_base, "", "table base relocation pair"),
        ):
            with self.subTest(reason=reason):
                self.assertEqual(self.link(asm, symbols), linked)
                with self.assertRaisesRegex(ValueError, reason):
                    trial_table(self.stem, TARGETS)

    def test_extra_vector_is_unsupported(self):
        words = [line for line in self.asm.splitlines() if ".word" in line]
        self.link(self.asm + "\n.section .rodata\n" + "\n".join(words) + "\n")
        with self.assertRaisesRegex(ValueError, "exactly one read-only vector"):
            trial_table(self.stem, TARGETS)
