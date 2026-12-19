"""No media, graphics libraries, or console build required."""

import itertools
from pathlib import Path
import subprocess
import tempfile
import unittest


class BeaconTests(unittest.TestCase):
    def test_draw_schedule_and_image_count(self):
        source = Path(__file__).resolve().parents[1] / "experiments/pose/beacon.c"
        with tempfile.TemporaryDirectory() as tmp:
            binary = Path(tmp) / "beacon"
            subprocess.run(["gcc", "-std=c11", "-Wall", "-Wextra", "-Werror",
                            "-pedantic", "-O2", source, "-o", binary], check=True)
            lines = iter(subprocess.check_output([binary], text=True).splitlines())

        # A sensor touch at step 2 is equality only. Step 3 trips, step 5 rearms.
        for pictures in ("aabcddd", "aaabbbb", "aaaaaaa"):
            for counts in itertools.product(range(3), repeat=7):
                draws = "".join(c * n for c, n in zip(pictures, reversed(counts)))
                self.assertEqual(next(lines), "...T.R.:" + draws, (pictures, counts))
        self.assertEqual(next(lines), ".......:aabddd")  # sampled only on draws
        self.assertEqual(next(lines), ".......:aaaaaaa")  # image ID drove reach
        self.assertIsNone(next(lines, None))
