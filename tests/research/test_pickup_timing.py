"""Media-free checks for the timing oracle and trace comparison."""

import unittest

from pickup_timing import Probe, check, expected


class TimingTests(unittest.TestCase):
    def test_strict_boundary_and_reversal(self):
        probe = Probe("equal", 0x4000)
        check(probe, [
            ("forward", 1), ("wait", 6), ("edge", 0x3800), ("miss", 0x30C),
            ("forward", 2), ("wait", 6), ("edge", 0x4000), ("miss", 0x30C),
            ("forward", 3), ("wait", 6), ("edge", 0x6800), ("full",), ("release", 0),
            ("wait", 6), ("reverse", 2), ("wait", 6), ("reverse", 1), ("wait", 6),
            ("reverse", 0), ("cleanup", 0, 0),
        ])
        self.assertEqual(expected(Probe("below", 0x3FFF)).count(("wait", 6)), 4)

    def test_end_marker_and_repeated_pose(self):
        check(Probe("two", length=2, repeat=True), [
            ("forward", 1), ("wait", 6), ("forward", 1), ("wait", 6),
            ("forward", 0), ("wait", 6), ("reverse", 1), ("wait", 6),
            ("reverse", 1), ("wait", 6), ("reverse", 0), ("cleanup", 0, 0),
        ])

    def test_reject_wrong_time_order_and_idle(self):
        probe = Probe("first", 0)
        events = expected(probe)
        for wrong in (events[:1] + [("wait", 5)] + events[2:],
                      events[:3] + [events[4], events[3]] + events[5:],
                      events[:-1] + [("cleanup", 0x303, 0)], events[:-1]):
            with self.subTest(wrong=wrong), self.assertRaises(ValueError):
                check(probe, wrong)
