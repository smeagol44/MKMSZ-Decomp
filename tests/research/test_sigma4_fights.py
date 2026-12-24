"""Media-free checks for the Sigma IV fight probes and their saved tables."""
import csv
import tempfile
import unittest
from collections import Counter
from pathlib import Path

from traces.combat import trace_native_cadence as native
from traces.combat.fight_lab import DOWN, HK, HP, LK, LP, RIGHT, WIRES, wires
from traces.combat.trace_fight_log import compare, steps, trim
from traces.combat.trace_fight_reference import BLOCKS, FILES, HEADS, MOVES, path, runs, sequence, tape

TABLES = Path("docs/campaigns/sigma/sigma4")


def rows(name):
    with (TABLES / f"{name}.tsv").open(newline="") as handle:
        return list(csv.DictReader(handle, delimiter="\t"))


class HelperTests(unittest.TestCase):
    def test_pad_bits_survive_the_mapping(self):
        self.assertEqual(sorted(WIRES), sorted(WIRES.values()))
        self.assertEqual(wires(HP | HK), WIRES[HP] | WIRES[HK])
        self.assertEqual(wires(RIGHT), RIGHT)

    def test_tape_adds_overlapping_parts(self):
        parts = ((0, 30, DOWN), (12, 12, HP))
        self.assertEqual([tape(parts, i) for i in (0, 12, 13, 31)], [DOWN, DOWN | HP, DOWN, 0])

    def test_runs_and_travel(self):
        self.assertEqual(runs([3, 3, 1, 3]), [[3, 2], [1, 1], [3, 1]])
        fighter = [(0x503, 256 * x, -256 * y) for x, y in ((1, 0), (2, 5), (4, 1))]
        self.assertEqual(sequence(fighter), "503*3")
        self.assertEqual(path(fighter, (0x303, 0, 0)), ("4.0", "5.0"))


class LogTests(unittest.TestCase):
    lab = [(0x103, 10, 0), (0x103, 11, 0), (0x60B, 12, 0)]

    def states(self, log, side="p"):
        return [found[-1] for found in compare(log, {4: [("kick", self.lab)]}, side)]

    def row(self, action, stream, health=100):
        return action, stream, 0, health, 4

    def test_trim_keeps_one_strike(self):
        raw = [(0x303, 0, 0, 0, 0, 0, 1), (0x103, 7, 0, 0, 0, 5, 2), (0x60B, 8, 0, 0, 0, 6, 3),
               (0x303, 0, 0, 0, 0, 0, 4)]
        self.assertEqual(trim(raw), [(0x103, 2, 7), (0x60B, 3, 8)])
        self.assertEqual(trim(raw, 5), [(0x103, 5, 7), (0x60B, 6, 8)])

    def test_whole_cut_and_other(self):
        idle = self.row(0x303, 1)
        kick = [self.row(a, s) for a, s, _ in self.lab]
        self.assertEqual(self.states([idle, *kick, idle]), ["whole"])
        self.assertEqual(self.states([idle, kick[0], self.row(0x503, 40, 90)]), ["cut short", "other"])
        self.assertEqual(self.states([idle, self.row(0x103, 10, 0), self.row(0x502, 40, 0)]), ["cut short"])
        # A pose held twice as long is a difference, not an interruption.
        self.assertEqual(self.states([idle, kick[0], kick[0], kick[1], kick[2], idle]), ["other"])

    def test_a_step_ends_when_the_counter_restarts(self):
        head = "extra,mode,state,p_action,p_stream,p_x,p_hp,p_kind\n"
        body = "0,0,2,303,1,0,9,4\n1,0,2,303,2,0,9,4\n0,0,2,103,3,0,9,4\n1,1,2,103,4,0,9,4\n0,0,2,103,5,0,9,4\n"
        with tempfile.TemporaryDirectory() as directory:
            log = Path(directory) / "log.csv"
            log.write_text(head + body)
            self.assertEqual(steps(log, "p"), [(0x303, 2, 0, 9, 4), None])


class NativeProbeTests(unittest.TestCase):
    def test_key_translation_is_a_permutation_of_four_buttons(self):
        self.assertEqual({native.KEYS.get(bit, bit) for bit in (HP, HK, LK, LP)}, {HP, HK, LK, LP})

    def test_edits_replace_single_lines(self):
        for name, old, new in native.CHARGE:
            self.assertTrue(name.startswith("absolute-zero/practice/"))
            self.assertNotEqual(old, new)

    def test_pads_repeat(self):
        self.assertEqual(native.duel_pads(1, 300), native.duel_pads(1, 300))
        self.assertEqual(len(native.duel_pads(2, 300)), 300)


class TableTests(unittest.TestCase):
    def test_headers_and_shapes(self):
        for name, head in HEADS.items():
            found = rows(name)
            self.assertEqual(list(found[0]), head)
            self.assertTrue(all(None not in r and None not in r.values() for r in found))

    def test_step_counts_add_up(self):
        for name, victim in (("moves", None), ("exchanges", None), ("reactions", "victim")):
            for row in rows(name):
                if row["steps"] == "-":
                    continue
                total = sum(int(part.split("*")[1]) for part in row["actions"].split())
                self.assertEqual(total, int(row["steps"]), (name, row))

    def test_every_move_and_kind_is_present(self):
        self.assertEqual([r["move"] for r in rows("moves")], [name for name, _ in MOVES])
        kinds = {int(r["kind"], 16): r["file"] for r in rows("attacks")}
        self.assertLessEqual(kinds.items(), FILES.items())

    def test_reactions_cover_both_fighters(self):
        count = Counter((r["index"], r["victim"]) for r in rows("reactions"))
        self.assertEqual(set(count.values()), {1})
        for index in range(BLOCKS):
            self.assertLessEqual({(f"{index:02x}", "player"), (f"{index:02x}", "enemy")}, set(count))

    def test_one_unit_per_step_is_never_faster(self):
        """The Aurora III charge. The first strike cannot come sooner than in stock."""
        for row in rows("attacks"):
            if "-" not in (row["strike"], row["strike_charge1"]):
                self.assertGreaterEqual(int(row["strike_charge1"]), int(row["strike"]), row)


if __name__ == "__main__":
    unittest.main()
