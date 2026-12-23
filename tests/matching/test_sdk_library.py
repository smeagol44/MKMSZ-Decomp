"""ROM-free checks of the SDK link: object order, globals, revision edits and measurements."""

from itertools import pairwise
import unittest

from external_sdk import LIBRARY, measure
from layout import rows
from native import records
from sdk_archive import members, search
from sdk_library import SECTIONS, bucket, extent, ordered
from sdk_revision import REVISION, revise
from sdk_trilogy import SP_STATUS, uses

JR_RA, NOP, JAL = 0x03E00008, 0, 0x0C000000


class LibraryTests(unittest.TestCase):
    def test_globals_keep_the_linker_table_order(self):
        table = [(int(r["address"], 16), r["name"]) for r in rows("config/sdk_symbols.tsv")]
        self.assertEqual(len(table), 24)
        self.assertEqual(ordered(table), [])
        # Neighbouring slots make the test sharp enough to reject the published name.
        published = [(a, "__CartRomHandle" if n == "CartRomHandle" else n) for a, n in table]
        self.assertNotEqual(ordered(published), [])
        self.assertTrue(all(0 <= bucket(n) < 4051 for _, n in table))

    def test_catalogs_tile_the_library(self):
        low, high = LIBRARY
        found = sorted(rows("config/sdk_external.tsv") + rows("config/sdk_overlap.tsv"), key=lambda r: r["start"])
        spans = [(int(r["start"], 16), int(r["start"], 16) + int(r["size"])) for r in found]
        self.assertEqual((spans[0][0], low), (low, SECTIONS[".text"]))
        self.assertLessEqual(spans[-1][1], high)
        self.assertTrue(all(a[1] <= b[0] for a, b in pairwise(spans)))
        units = {r["unit"]: r["text"] for r in rows("config/sdk_objects.tsv")}
        starts = [int(t, 16) for t in units.values() if t != "-"]
        self.assertEqual(starts, sorted(starts))
        for r in found:
            self.assertGreaterEqual(int(r["start"], 16), int(units[r["unit"]], 16))
            self.assertEqual(r["profile"].startswith("revised"), r["unit"] in REVISION)
        local = {r["start"] for r in records() if r["scope"] == "global" and r["status"] == "match"}
        self.assertFalse(local & {r["start"] for r in rows("config/sdk_external.tsv")})
        self.assertLessEqual({r["start"] for r in rows("config/sdk_overlap.tsv")}, local)

    def test_measurements_stay_separate(self):
        result = measure()
        game, sdk = result["game"], result["sdk"]
        self.assertEqual(game["matching_c"] + game["assembly"] + game["zeros"], game["bytes"])
        self.assertEqual(sdk["routines"] + sdk["padding"], sdk["bytes"])
        self.assertEqual((sdk["identified"], sdk["reproduced"]), (24272, 24272))
        matching = sum(int(r["end"], 16) - int(r["start"], 16) for r in records() if r["status"] == "match")
        self.assertEqual(game["matching_c"] + sdk["overlap"], matching)

    def test_revision_edits_fail_closed(self):
        self.assertEqual(revise("audio/save", "#line 33\n"), "#line 34\n")
        self.assertEqual(revise("audio/save", "#line 33\n", {("audio/save", 0)}), "#line 33\n")
        self.assertEqual(revise("io/unlisted", "same"), "same")
        with self.assertRaisesRegex(ValueError, "found nothing"):
            revise("audio/save", "#line 330\n")

    def test_archive_search_repeats_until_nothing_is_added(self):
        symbols = {"a": ({"a"}, {"c"}), "b": ({"b"}, set()), "c": ({"c"}, {"b"}), "d": ({"d"}, set())}
        self.assertEqual(search(list("abcd"), symbols, {"a"}), ["a", "c", "b"])
        self.assertEqual(members("sin.o\nenv.o\nunused.o\nai.o\n", ["io/ai", "gu/sin", "audio/env"]),
                         ["audio/env", "gu/sin", "io/ai"])
        with self.assertRaises(ValueError):
            members("sin.o\n", ["gu/sin", "io/ai"])

    def test_routine_extent_keeps_delay_slots_only(self):
        self.assertEqual(extent([JR_RA, NOP, NOP, NOP], 0, 4), 2)
        self.assertEqual(extent([JAL, NOP, NOP, NOP], 0, 4), 4)
        self.assertEqual(extent([0x24020001, NOP, NOP, NOP], 0, 4), 1)
        with self.assertRaises(ValueError):
            extent([NOP, NOP], 0, 2)

    def test_register_store_needs_its_own_base(self):
        store = [0x24090008, 0x3C01A404, 0xAC290010]  # li t1,8; lui at,0xa404; sw t1,0x10(at)
        self.assertTrue(uses(store, [(9, 8)], SP_STATUS))
        self.assertFalse(uses(store, [(9, 0x8008)], SP_STATUS))
        self.assertFalse(uses([store[0], 0x3C01A450, store[2]], [(9, 8)], SP_STATUS))


if __name__ == "__main__":
    unittest.main()
