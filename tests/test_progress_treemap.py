import unittest
import xml.etree.ElementTree as ET
from math import isclose

from layout import Region
from progress_treemap import Block, MAP, collect, partition_blocks, render, tiles
from progress_dashboard import current


class TreemapTests(unittest.TestCase):
    def test_gap_partition_and_overlay_identity(self):
        regions = [Region(0x1000, 0x1050, "asm", "startup"),
                   Region(0x1050, 0x1100, "cpu", "global"),
                   Region(0x2000, 0x2010, "cpu", "overlay_a"),
                   Region(0x3000, 0x3010, "cpu", "overlay_b")]
        entries = [Block("global", 0x80000450, 0x80000460, "a", "match"),
                   Block("global", 0x80000450, 0x80000460, "sdk alias", "sdk"),
                   Block("overlay_a", 0x802ECE30, 0x802ECE34, "b", "match"),
                   Block("overlay_b", 0x802ECE30, 0x802ECE38, "c", "match")]
        groups = partition_blocks(regions, entries)
        self.assertEqual(sum(b.size for b in groups["global"]), 0x100)
        self.assertEqual([b.status for b in groups["global"]], ["gap", "match", "gap"])
        self.assertEqual(groups["overlay_a"][0].name, "b")
        self.assertEqual(groups["overlay_b"][0].name, "c")
        with self.assertRaises(ValueError):
            partition_blocks(regions, entries + [
                Block("global", 0x80000454, 0x80000468, "overlap", "match")])

    def test_area_proportions_and_nonoverlap(self):
        items = [4, 12, 23, 60, 101]
        boxes = list(tiles(items, MAP, lambda n: n))
        x, y, w, h = MAP
        for n, (a, b, c, d) in boxes:
            self.assertTrue(isclose(c * d, w * h * n / sum(items)))
            self.assertGreaterEqual(a, x)
            self.assertGreaterEqual(b, y)
            self.assertLessEqual(a+c, x+w+1e-9)
            self.assertLessEqual(b+d, y+h+1e-9)
        for i, (_, (a,b,c,d)) in enumerate(boxes):
            for _, (e,f,g,h_) in boxes[:i]:
                if min(b+d,f+h_)-max(b,f) > 1e-9:
                    self.assertLessEqual(min(a+c,e+g)-max(a,e), 1e-9)

    def test_live_manifest_reconciliation_and_svg(self):
        snapshot = current()
        groups = collect()
        blocks = [b for group in groups.values() for b in group]
        svg = render(groups, snapshot)
        self.assertEqual(svg, render(groups, snapshot))
        root = ET.fromstring(svg)
        rects = root.findall(".//{http://www.w3.org/2000/svg}rect")
        self.assertEqual(sum(r.get("class") == "tile" for r in rects), len(blocks))
        self.assertEqual(sum(b.status == "match" for b in blocks), snapshot[0])
        self.assertEqual(sum(b.size for b in blocks), snapshot[2])
        with self.assertRaises(ValueError):
            render(groups, (snapshot[0], snapshot[1]+4, snapshot[2]))


if __name__ == "__main__":
    unittest.main()
