"""Boundary checks with invented metadata. No emulation or game files."""

import struct
import unittest
from unittest.mock import patch

import pickup_reference as ref


class ReferenceTests(unittest.TestCase):
    def setUp(self):
        self.records = [dict(scope="overlay_bridge", owner="overlay_bridge", index=i,
                             name="bridge_icon_award", status="match", offset=i*48,
                             stage=8, kind=0, category="ordinary", parameter=0x8000 + i)
                        for i in range(2)]

    def select(self, distance=0x30000):
        blob = b"".join(struct.pack(">12I", distance*i, 1000-i, 0, 1, 0, 0x8000+i,
                                    0x81234560, 32, 32, i, 0, 0) for i in range(2))
        with patch.object(ref, "locations", return_value=self.records):
            return ref.select(blob, "bridge")

    def test_scoped_callback_and_geometry(self):
        self.assertEqual(len(self.select()), 2)
        with self.assertRaisesRegex(ValueError, "isolated contacts"):
            self.select(distance=1)
        self.records[1]["owner"] = "overlay_wind"
        with self.assertRaisesRegex(ValueError, "callback owner"):
            self.select()

    def test_no_record_or_prediction_substitution(self):
        items = self.select()
        with patch.object(ref, "select", return_value=items), patch.object(ref, "run") as run:
            with self.assertRaisesRegex(KeyError, "bridge/0-1/8"):
                ref.compare(b"", {}, ["bridge"])
            run.assert_not_called()
        self.records.pop()
        with self.assertRaisesRegex(ValueError, "missing records"):
            self.select()
