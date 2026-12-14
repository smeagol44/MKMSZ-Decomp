import unittest
from pathlib import Path

from large import split_joined_call
from layout import digest
from restarts import installed


class MidwayTests(unittest.TestCase):
    def test_baseline(self):
        lines = Path("config/matches.sha256").read_bytes().splitlines(keepends=True)
        self.assertEqual(
            digest(b"".join(lines[:692])),
            "18df7dbd1cd78ddc14ecae0d804eaac84e6e059bbfc29ea98aa1af1f8a3e687e",
        )

    def test_restart(self):
        seq = [
            0x3C02802F,
            0x8C42CE20,
            0x3C058002,
            0x24A5FFF0,
            0x24440008,
            0x24430620,
            0xAC4506F0,
            0xAC43000C,
            0xAC430010,
            0x0C01F2E1,
            0xAC450008,
        ]
        code = dict(enumerate(seq))
        code = {4 * i: w for i, w in code.items()}
        self.assertEqual(installed(code, 36, set()), 0x8001FFF0)
        self.assertIsNone(installed(code, 36, {12}))
        code[40] = 0
        self.assertIsNone(installed(code, 36, set()))

    def test_split(self):
        source = """s8 func_80001000();
    s32 var_x;
    s32 var_y;
    s8 var_r;
    if (flag) {
        var_r = func_80001000();
        var_x = 1;
        var_y = 2;
    } else {
        var_r = func_80001000();
        var_x = 3;
        var_y = 4;
    }
    func_80002000(var_x, var_y, 0, var_r);"""
        (result,) = split_joined_call(source)
        self.assertIn("func_80002000(3, 4, 0, func_80001000());", result)
        self.assertFalse(list(split_joined_call(source + "\n    return var_r;")))
