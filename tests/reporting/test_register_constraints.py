"""Manifest consistency and synthetic fixtures. No game data."""

import unittest

from register_constraints import inventory, verify


class RegisterTests(unittest.TestCase):
    def test_maintained_inventory(self):
        count, size = verify()
        self.assertGreater(count, 0)
        self.assertGreater(size, 0)

    def test_helper_is_charged_to_each_caller_only(self):
        code = '''
            static __inline__ int step(int x) {
                register int keep __asm__("$17") = x;
                __asm__ __volatile__("" : : "r"(keep));
                return keep;
            }
            int a(void) { return step(1) + step(2); }
            int b(void) { return step(0); }
            void c(void) { const char *s = "asm } step("; }
        '''
        sites = ' keep=$17 volatile::"r"(keep)'
        self.assertEqual(inventory(code, {"a", "b", "c"}),
                         {"a": "step×2" + sites, "b": "step×1" + sites})

    def test_tied_only_and_unsupported_forms(self):
        code = 'int a(int n) { asm("" : "=r"(n) : "0"(n)); return n; }'
        self.assertEqual(inventory(code, {"a"}), {"a": ':"=r"(n):"0"(n)'})
        with self.assertRaises(ValueError):
            inventory(code.replace('""', '"nop"'), {"a"})
        with self.assertRaises(ValueError):
            inventory(code, {"unrelated"})

    def test_float_registers_are_inventoried_and_bounded(self):
        code = 'float a(void) { register float x __asm__("$f8") = 1; return x; }'
        self.assertEqual(inventory(code, {"a"}), {"a": "x=$f8"})
        for bad in ("$f32", "$32", "$foo"):
            with self.assertRaises(ValueError):
                inventory(code.replace("$f8", bad), {"a"})
