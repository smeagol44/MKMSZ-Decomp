"""ROM-free round trip of the package codec in tools/packages.py."""

import random
import unittest

from packages import decode, encode


class PackageCodecTests(unittest.TestCase):
    def test_round_trip(self):
        rng = random.Random(7)
        samples = [
            b"",
            b"A",
            b"ABABABABABABA" * 50,
            bytes(rng.randrange(4) for _ in range(30000)),
            bytes(rng.randrange(256) for _ in range(20000)),
        ]
        for data in samples:
            stream = encode(data)
            self.assertEqual(stream[:4], len(data).to_bytes(4, "big"))
            # The decoder requires at least two bytes after the size word.
            padded = stream + b"\0" * 4
            out, used, clears, width, _ = decode(padded)
            self.assertEqual(bytes(out), data)
            self.assertEqual(used, len(stream))
            self.assertGreaterEqual(clears, 1)

    def test_full_dictionary_resets(self):
        rng = random.Random(3)
        data = bytes(rng.randrange(256) for _ in range(60000))
        _, _, clears, width, _ = decode(encode(data) + b"\0" * 4)
        self.assertGreater(clears, 1)
        self.assertEqual(width, 12)


if __name__ == "__main__":
    unittest.main()
