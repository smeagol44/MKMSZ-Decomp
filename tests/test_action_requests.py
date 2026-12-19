"""Small control-flow fixtures for the local request census. No game input."""
import unittest

from trace_action_requests import SELECT, UNKNOWN, propagate

BASE = 0x80002000
CALL = 0x0C000000 | ((SELECT >> 2) & 0x3FFFFFF)
STORE = 0xA48506DC  # sh a1,0x6dc(a0)


def run(*words):
    return propagate({BASE + 4*i: w for i, w in enumerate(words)}, BASE, {})


class RequestTests(unittest.TestCase):
    def test_low_half_in_delay_slot_then_kill_volatile(self):
        maps, stores = run(0x3C058001, CALL, 0x24A5FFFC, STORE)
        self.assertEqual(maps[BASE+4], {0x8000FFFC})
        self.assertEqual(stores[BASE+12], UNKNOWN)

    def test_saved_register_survives_call(self):
        _, stores = run(0x24100015, CALL, 0, 0xA49006DC)
        self.assertEqual(stores[BASE+12], {21})

    def test_branch_likely_annuls_assignment_on_fallthrough(self):
        # beql a0,zero,+2. Taken sets 3. Fallthrough keeps 2.
        _, stores = run(0x24050002, 0x50800002, 0x24050003, STORE, STORE)
        self.assertEqual(stores[BASE+12], {2})
        self.assertEqual(stores[BASE+16], {2, 3})

    def test_unknown_arm_dominates(self):
        # A load into a1 on one path invalidates the prior constant at the join.
        _, stores = run(0x24050002, 0x10800002, 0, 0x8C850000, STORE)
        self.assertIn(None, stores[BASE+16])

    def test_bounded_loop_widens_to_unknown(self):
        _, stores = run(0x24050000, 0x24A50001, 0x1480FFFE, 0, STORE)
        self.assertIn(None, stores[BASE+16])
