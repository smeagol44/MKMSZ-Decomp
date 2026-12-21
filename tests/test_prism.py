"""Media-free checks for Prism I tooling (tools/prism_timing.py, tools/prism_assets.py).

The private-media probes run through ``python3 tools/prism_timing.py --rom ROM
--ps1 ZIP`` and ``python3 tools/prism_assets.py --rom ROM --ps1 ZIP``. These tests
cover the pure scheduler model and the format readers on original synthetic
fixtures only."""

import struct
import unittest

import prism_assets as assets
import prism_timing as timing


class SchedulerModel(unittest.TestCase):
    def test_normal_dispatch_subtracts_extra_plus_one(self):
        woken, waits = timing.model_dispatch([3, 4, 1], [0x200] * 3, 2, 0, [9, 9, 9])
        self.assertEqual(woken, [0, 2])
        self.assertEqual(waits, [9, 1, 9])

    def test_negative_and_wrap(self):
        woken, waits = timing.model_dispatch([-0x8000, 0x7FFF], [0] * 2, 0, 1, [5, 5])
        # The stock halfword arithmetic wraps -0x8000 - 1 to +0x7FFF, so it sleeps on.
        self.assertEqual(woken, [])
        self.assertEqual(waits, [0x7FFF, 0x7FFE])

    def test_restricted_mode_counts_class_four_only(self):
        woken, waits = timing.model_dispatch([1, 1, 2], [0x400, 0x200, 0x4FF], 9, 3, [7, 7, 7])
        self.assertEqual(woken, [0])
        self.assertEqual(waits, [7, 1, 1])
        woken, waits = timing.model_dispatch([0], [0x400], 2, 4, [3])
        self.assertEqual((woken, waits), ([], [-1]))   # exact transition only

    def test_phase_rounding(self):
        self.assertEqual([timing.model_phase_ticks(t) for t in range(7)], [0, 1, 2, 2, 4, 4, 6])
        self.assertEqual(timing.model_phase_ticks(0xFFFF), 0xFFFE)

    def test_rate_advances_count_calls(self):
        self.assertEqual(timing.model_rate_advances(1, 5), 5)
        self.assertEqual(timing.model_rate_advances(4, 9), 3)    # calls 1, 5 and 9
        self.assertEqual(timing.model_rate_advances(0xFFF, 4), 0)

    def test_latency_is_not_scale_invariant(self):
        table = dict(timing.latency_table((1, 2, 3)))
        self.assertEqual(table[1], [1, 2, 3])
        self.assertEqual(table[4], [2, 4, 3])   # slower dispatch, shorter wait
        self.assertEqual(table[6], [3, 4, 6])


def script(fmt, *values):
    return b"".join(struct.pack(fmt + "I", v) for v in values)


class Formats(unittest.TestCase):
    def test_groups(self):
        n = bytes.fromhex("00010002 11223344 0a0b0c0d 01020304".replace(" ", ""))
        p = bytes.fromhex("01000200 44332211 0a0b0c0d ffffffff".replace(" ", ""))
        self.assertEqual(assets.groups(n, p), {"half": 1, "word": 1, "bytes": 1, "other": 1})

    def test_script_decoder_and_halves(self):
        for fmt in "<>":
            data = script(fmt, 0x1000, 6, 1, 4, 10, 0x00050006, 0, 2)
            tokens = assets.decode_script(data, fmt, 0, len(data))
            self.assertEqual([t[1] for t in tokens], ["frame", 6, 10, "end", 2])
            self.assertEqual(tokens[1][2], (1, 4))
        big = struct.pack(">hh", -3, 7)
        little = struct.pack("<hh", -3, 7)
        self.assertEqual(assets.halves(struct.unpack(">I", big)[0], ">"),
                         assets.halves(struct.unpack("<I", little)[0], "<"))

    def test_frame_geometry(self):
        for fmt in "<>":
            h = fmt + "hhhh"
            data = bytearray(64)
            struct.pack_into(fmt + "II", data, 0, 12, 0)           # shape: one descriptor
            struct.pack_into(fmt + "I", data, 12, 40)               # image offset
            struct.pack_into(h, data, 16, 52, 96, -20, 32)
            self.assertEqual(assets.frame_geometry(bytes(data), fmt, 0), ((52, 96, -20, 32),))

    def image(self, fmt):
        """One model, 4 bpp, two-row blocks; an 8 x 2 image: one pattern, one empty run."""
        model = struct.pack(fmt + "IH", 0, 4) + struct.pack(fmt + "13H", *[1] * 13)
        model += struct.pack(fmt + "3H", 1, 1, 1) + bytes(2) + struct.pack(fmt + "13I", *range(0, 26, 2))
        model += struct.pack(fmt + "3I", 0, 2, 4)
        self.assertEqual(len(model), 104)
        table = struct.pack(fmt + "HH", 2, 1) + model
        patterns = bytes.fromhex("00000000") + bytes.fromhex("12345678")
        head = table + patterns
        image = len(head)
        # Bits: model 000000, code 0000 + index 1, code 1101 (13) + extra 0.
        bits = "000000" + "0000" + "1" + "1101" + "0"
        value = int(bits.ljust(32, "0"), 2)
        stream = struct.pack(">I" if fmt == ">" else "<I", value)
        body = struct.pack(fmt + "IiI", 0x05000000, -image, 2 << 16 | 8) + stream
        return head + body, image

    def test_type5_both_bit_orders(self):
        want = bytes([1, 2, 3, 4, 0, 0, 0, 0, 5, 6, 7, 8, 0, 0, 0, 0])
        for fmt in "<>":
            data, image = self.image(fmt)
            self.assertEqual(assets.type5_images(data, fmt), [(image, 2, 8, 0)])
            width, height, pixels, used = assets.decode_type5(data, image, fmt)
            self.assertEqual((width, height, pixels, used), (8, 2, want, 16))


if __name__ == "__main__":
    unittest.main()
