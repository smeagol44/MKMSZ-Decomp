"""Media-free controls for the private emulator trace reader."""
import contextlib
import io
import unittest

from traces.stages.trace_selector import COUNT, MAPS, MAP_A, PLAYER, POOL, REQUEST, VECTOR, check, phys


class SelectorTraceTests(unittest.TestCase):
    def replay(self, request):
        write_pc = 0x80028378
        source = MAPS[0]
        address = phys(POOL + REQUEST)
        # Synthetic clone, player publication, map read and indexed consumption.
        events = f"""az init 1 0 0
az transfer 1
az depth 40
az w {write_pc:x} {address:x} ffff0000 {request << 16:x} 0 0
az w 80000000 {phys(PLAYER):x} ffffffff {POOL:x} 0 0
az w 8002b070 {phys(MAP_A):x} ffffffff {source:x} 0 0
az map 0 0 {source:x} {POOL:x} {phys(source):x} 0
az entry {address:x} 0 0 0
az w 80028f94 {address:x} ffff0000 0 0 0
az slot {phys(VECTOR):x} 80029000
"""
        writers = {("global", write_pc): {request}, ("global", 0x80028F94): {0}}
        with contextlib.redirect_stdout(io.StringIO()):
            return check("temple", events.encode(), {source: 0, VECTOR: 0x80029000}, writers)

    def test_indexed_read(self):
        events, _, slots = self.replay(0)
        self.assertEqual(events["entry"], 1)
        self.assertEqual(slots, {0: 1})

    def test_reject_out_of_domain_store_before_entry(self):
        with self.assertRaisesRegex(ValueError, "80028378"):
            self.replay(COUNT)
