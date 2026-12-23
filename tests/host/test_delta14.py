"""Delta XIV: the Aurora V patch, the host painter and the comparison tools.

Media-free. The probes need the owner's image and are exercised by the
commands in experiments/delta14/README.md, not here.
"""

import importlib.util
import json
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
D14 = ROOT / "experiments/delta14"


def load(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


compare = load("delta14_compare", D14 / "compare_order.py")
prepare = load("delta14_prepare", D14 / "prepare.py")
try:
    import numpy  # noqa: F401
    analyze = load("delta14_analyze", D14 / "analyze.py")
except ImportError:
    analyze = None


def compiler():
    return shutil.which("cc") or shutil.which("gcc") or shutil.which("clang")


HARNESS = r"""
#include "painter.h"
#include <stdio.h>
static Painter p;
static void show(const char *name)
{
    PaintItem out[64];
    unsigned n = painter_emit(&p, out, 64);
    printf("%s", name);
    for (unsigned i = 0; i < n; ++i) printf(" %u:%u", out[i].kind, out[i].index);
    printf(" dropped=%u\n", p.dropped);
}
int main(void)
{
    painter_reset(&p);
    painter_submit(&p, 5, 1, (PaintItem){0, 1});
    painter_submit(&p, 5, 2, (PaintItem){0, 2});
    painter_submit(&p, 5, 1, (PaintItem){0, 3});
    painter_submit(&p, 3, 7, (PaintItem){1, 4});
    painter_submit(&p, 10, 7, (PaintItem){1, 5});
    show("group");
    painter_reset(&p);
    painter_submit(&p, 1024 + 7, 1, (PaintItem){0, 1});
    painter_submit(&p, -1, 1, (PaintItem){0, 2});
    show("mask");
    painter_reset(&p);
    painter_submit(&p, 4, 1, (PaintItem){0, 1});
    painter_prepend(&p, 4, 1, (PaintItem){3, 2});
    painter_submit(&p, 4, 1, (PaintItem){0, 3});
    show("prepend");
    painter_reset(&p);
    for (int i = 0; i < PAINT_LIMIT + 3; ++i) painter_submit(&p, 0, 1, (PaintItem){0, 0});
    printf("limit %u %u\n", p.count, p.dropped);
    printf("keys %d %d %d %d\n", painter_face_key(2, 2048, 4), painter_face_key(3, -40, 4),
           painter_sprite_key(1, 2, 512, 4), painter_sprite_key(0, 2, -10, 4));
    return 0;
}
"""


class PatchTest(unittest.TestCase):
    """The patch is for native/ at 5d3e198. Once Aurora V adopts it, or native/
    moves on, the copy is not rebuilt here and these checks say why."""

    @classmethod
    def setUpClass(cls):
        cls.state = prepare.base_state()
        cls.tmp = tempfile.TemporaryDirectory()
        cls.native = None
        if cls.state == "base":
            tree = Path(cls.tmp.name) / "tree"
            subprocess.run(["python3", str(D14 / "prepare.py"), str(tree)], check=True, capture_output=True)
            cls.native = tree / "native"

    @classmethod
    def tearDownClass(cls):
        cls.tmp.cleanup()

    def test_patch_applies_to_merged_native(self):
        if self.state != "base":
            self.skipTest(f"native/ is {self.state}; aurora-v.patch targets {prepare.BASE}")
        for name in ("temple/painter.c", "temple/painter.h"):
            self.assertTrue((self.native / name).is_file(), name)
        self.assertIn("painter.c", (self.native / "temple/CMakeLists.txt").read_text())
        visual = (self.native / "temple/visual.h").read_text()
        for field in ("PaintItem order[ORDER_LIMIT]", "silhouettes[SPRITE_LIMIT]", "layers_drawn"):
            self.assertIn(field, visual)
        temple = (self.native / "player/temple.h").read_text()
        self.assertIn("uint16_t key, texture;", temple)
        self.assertEqual(prepare.base_state(self.native.parent), "applied")
        for path, body in prepare.new_files().items():
            self.assertEqual((self.native.parent / path).read_text(), body, path)

    def test_patch_touches_only_presentation(self):
        self.assertEqual(sorted(path for path, _, _ in prepare.touched()), sorted([
            "native/player/temple.c", "native/player/temple.h", "native/temple/CMakeLists.txt",
            "native/temple/painter.c", "native/temple/painter.h", "native/temple/visual.c",
            "native/temple/visual.h"]))
        self.assertIn(self.state, ("base", "applied", "moved"))

    def test_scratch_output_refuses_unrelated_paths(self):
        with tempfile.TemporaryDirectory() as tmp:
            tmp = Path(tmp)
            keep = tmp / "keep"
            keep.mkdir()
            (keep / "notes.txt").write_text("mine")
            link = tmp / "link"
            link.symlink_to(keep, target_is_directory=True)
            for target in (keep, link, ROOT / "docs", ROOT, tmp / "file"):
                if target.name == "file":
                    target.write_text("x")
                with self.assertRaises(SystemExit, msg=str(target)):
                    prepare.scratch(target)
            r = subprocess.run(["python3", str(D14 / "prepare.py"), str(keep)], capture_output=True, text=True)
            self.assertNotEqual(r.returncode, 0)
            self.assertEqual((keep / "notes.txt").read_text(), "mine")
            self.assertEqual(prepare.scratch(tmp / "new"), (tmp / "new").resolve())
            marked = tmp / "marked"
            marked.mkdir()
            (marked / prepare.MARK).write_text("")
            self.assertEqual(prepare.scratch(marked), marked.resolve())

    @unittest.skipUnless(compiler(), "no C compiler")
    def test_painter_matches_console_rules(self):
        with tempfile.TemporaryDirectory() as tmp:
            for path, body in prepare.new_files().items():
                (Path(tmp) / Path(path).name).write_text(body)
            src = Path(tmp) / "t.c"
            src.write_text(HARNESS)
            exe = Path(tmp) / "t"
            subprocess.run([compiler(), "-std=c11", "-Wall", "-Werror", "-I", tmp,
                            str(src), str(Path(tmp) / "painter.c"), "-o", str(exe)], check=True)
            out = subprocess.run([str(exe)], check=True, capture_output=True, text=True).stdout.splitlines()
        # Bucket 10 first, then bucket 5: B (head), then C grouped before A.
        self.assertEqual(out[0], "group 1:5 0:2 0:3 0:1 1:4 dropped=0")
        # Keys wrap to ten bits: -1 is bucket 1023, 1031 is bucket 7.
        self.assertEqual(out[1], "mask 0:2 0:1 dropped=0")
        # A prepend goes to the head without a search, and later nodes group with it.
        self.assertEqual(out[2], "prepend 0:3 3:2 0:1 dropped=0")
        self.assertEqual(out[3], "limit 4096 3")
        # Layer 2 at depth 512 is bucket 72; Sub-Zero's bias of 1 gives 73.
        # Negative sums shift arithmetically; sprite depths divide toward zero.
        self.assertEqual(out[4], "keys 72 95 73 63")


def node(tex, bucket, verts, tiles=1, kind=0, mode=0x0C084000, color=255):
    return {"b": bucket, "k": kind, "tex": tex, "pal": 0, "mode": mode, "tiles": tiles,
            "v": [[x, y, z, 0, 0, color, color, color, 255] for x, y, z in verts]}


def square(x0, y0, x1, y1, z=256):
    return [(x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z)]


class CompareTest(unittest.TestCase):
    def frame(self):
        floor = node(2200, 300, square(-40, 30, 40, 60))
        band_top = node(32, 72, square(-10, -40, 10, 0), tiles=0, mode=0x0C087008)
        band_low = node(32, 72, square(-10, 0, 10, 40), tiles=0, mode=0x0C087008)
        shadow = node(32, 72, square(-10, 36, 10, 40), tiles=0, mode=0x404240, color=0)
        offscreen = node(2201, 200, square(400, 0, 440, 20))
        return {
            "step": 1,
            "queue": [floor, offscreen, shadow, band_low, band_top],
            "aurora": {
                "quads": [{"d": 1024, "o": 0, "key": 300, "tex": 2200, "classic": 1,
                           "p": [[-40, 30], [40, 30], [40, 60], [-40, 60]]}],
                "sprites": [{"image": 1, "wh": [20, 80], "x": -10, "y": -40, "w": 20, "h": 80,
                             "ground": 40, "shadow": 1, "rope": 0, "flip": [0, 0]}],
                "keys": [[72, 32]],
                "silhouettes": [{"x": -10, "y": 36, "w": 20, "h": 4, "tex": 32}],
                "order": [[0, 0], [2, 0], [1, 0]],
            },
        }

    def test_tokens_merge_bands_and_skip_invisible_nodes(self):
        f = self.frame()
        expected = [("face", 2200, 300), ("silhouette", 32, 72), ("sprite", 32, 72)]
        self.assertEqual(compare.original_tokens(f), expected)
        self.assertEqual(compare.aurora_tokens(f), expected)
        self.assertEqual(len(compare.original_tokens(f, everything=True)), 4)

    def test_visible_needs_area_inside_the_view(self):
        self.assertTrue(compare.visible([(-10, -10), (10, -10), (10, 10), (-10, 10)]))
        self.assertFalse(compare.visible([(170, 0), (190, 0), (190, 10), (170, 10)]))
        # A sliver whose first corner triangle is under 8 square pixels.
        self.assertFalse(compare.visible([(0, 0), (40, 0.1), (40, 0.4), (0, 0.3)]))
        self.assertFalse(compare.visible([(0, 0), None, (1, 1), (0, 1)]))

    def test_placement_matches_each_actor(self):
        f = self.frame()
        errors = dict(compare.placement(f))
        self.assertEqual(errors, {"sprite": 0.0, "silhouette": 0.0})
        f["aurora"]["sprites"][0]["y"] = -39
        self.assertEqual(dict(compare.placement(f))["sprite"], 1.0)


@unittest.skipUnless(analyze, "numpy not installed")
class AnalyzeTest(unittest.TestCase):
    def test_raster_counts_pixel_centres(self):
        sl, m = analyze.raster([(-2, -2), (2, -2), (2, 2), (-2, 2)])
        self.assertEqual(int(m.sum()), 16)
        sl, m = analyze.raster([(-2, 2), (2, 2), (2, -2), (-2, -2)])
        self.assertEqual(int(m.sum()), 16)
        self.assertIsNone(analyze.raster([(500, 0), (510, 0), (510, 5), (500, 5)]))

    def test_console_order_keeps_sprite_over_floor(self):
        f = CompareTest().frame()
        owner = analyze.paint_original(f)
        loss = analyze.sprite_loss_original(f, owner)
        self.assertEqual([(x["tex"], x["geometry"]) for x in loss], [(32, 0)])

    def test_aurora_iv_front_pass_covers_feet(self):
        f = CompareTest().frame()
        del f["aurora"]["order"]
        # Depth sum 1024 is below Aurora IV's 1,960 front threshold.
        loss = analyze.sprite_loss_aurora(f)
        self.assertEqual([(x["pixels"], x["geometry"]) for x in loss], [(1600, 200)])


class ResultsTest(unittest.TestCase):
    def test_recorded_numbers_are_consistent(self):
        r = json.loads((D14 / "results.json").read_text())
        order = r["presentation_order_aurora_v_patch"]
        for part in ("route", "retries"):
            self.assertLessEqual(order[part]["identical_order"], order[part]["frames"])
        cov = r["sprite_pixels_owned_by_scene_geometry"]
        for cls in ("fighter", "lying"):
            iv = cov["route_aurora_iv"][cls]
            v = cov["route_aurora_v_patch_4x3"][cls]
            self.assertGreater(iv["aurora"]["share"], 3 * iv["original"]["share"])
            self.assertLess(abs(v["aurora"]["share"] - v["original"]["share"]), 0.002)
        self.assertEqual(r["base"]["rom_sha256"],
                         "9c18254abf6722b95aa782fcd310bd95f6bcf147da66beb77ce32ca90673ffc6")


if __name__ == "__main__":
    unittest.main()
