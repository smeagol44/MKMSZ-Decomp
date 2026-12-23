"""Delta XII: frame generator, command census, framebuffer comparison and SDK census.

Media-free. The renderer harnesses need external checkouts, a display and a
Vulkan or OpenGL driver; they are exercised by experiments/delta12/run.py, not
here. The frame generator runs here only where an i386 static link works.
"""

import importlib.util
import json
from pathlib import Path
import re
import shutil
import struct
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
D12 = ROOT / "experiments/delta12"


def load(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


census = load("delta12_census", D12 / "frame/census.py")
runner = load("delta12_run", D12 / "run.py")
fbdiff = load("delta12_fbdiff", D12 / "compare/fbdiff.py")
sdk = load("delta12_sdk", D12 / "sdk_coverage.py")

EMITTERS = ["draw_start", "draw_nodes", "actor_update", "segment_wp_80001228"]


def can_link_i386():
    if not shutil.which("gcc"):
        return False
    with tempfile.TemporaryDirectory() as tmp:
        src = Path(tmp) / "t.c"
        src.write_text("#include <stdio.h>\nint main(void){return puts(\"\")<0;}\n")
        r = subprocess.run(["gcc", "-m32", "-static", str(src), "-o", str(Path(tmp) / "t")],
                           capture_output=True)
        if r.returncode:
            return False
        try:
            # Some hosts compile i386 but cannot execute it: skip there.
            return subprocess.run([str(Path(tmp) / "t")], capture_output=True, timeout=30).returncode == 0
        except (OSError, subprocess.SubprocessError):
            return False


def image(words):
    """A word-swapped RDRAM image with (physical, w0, w1) commands placed."""
    ram = bytearray(0x400000)
    for address, w0, w1 in words:
        struct.pack_into("<II", ram, address, w0, w1)
    return bytes(ram)


def emitter_opcodes():
    """Opcode bytes written by the matching C emitters, from their literals."""
    ops = set()
    for name in EMITTERS:
        text = (ROOT / f"src/n64/resident/render/{name}.c").read_text()
        for m in re.finditer(r"EMIT\(\s*(?:COORD\()?\s*0x([0-9A-Fa-f]{8})", text):
            ops.add(int(m[1], 16) >> 24)
        for m in re.finditer(r"->w0\s*=\s*0x([0-9A-Fa-f]{8})", text):
            ops.add(int(m[1], 16) >> 24)
    return ops


class Census(unittest.TestCase):
    def test_follows_calls_and_segments(self):
        ram = image([
            (0x1000, 0xBC000406, 0x00300000),   # segment 1 = 0x300000
            (0x1008, 0x06000000, 0x00002000),   # call 0x2000
            (0x1010, 0x06000000, 0x01000100),   # call segment 1 + 0x100
            (0x1018, 0xB8000000, 0),
            (0x2000, 0xE7000000, 0), (0x2008, 0xB8000000, 0),
            (0x300100, 0xE9000000, 0), (0x300108, 0xB8000000, 0),
        ])
        stream = census.walk(ram, 0x80001000)
        self.assertEqual([w0 >> 24 for _, _, w0, _ in stream],
                         [0xBC, 0x06, 0xE7, 0xB8, 0x06, 0xE9, 0xB8, 0xB8])
        self.assertEqual([d for _, d, _, _ in stream], [0, 0, 1, 1, 0, 1, 1, 0])

    def test_branch_does_not_return(self):
        ram = image([(0x1000, 0x06010000, 0x2000), (0x1008, 0xFF000000, 0),
                     (0x2000, 0xB8000000, 0)])
        stream = census.walk(ram, 0x1000)
        self.assertEqual(len(stream), 2)

    def test_missing_end_is_an_error(self):
        ram = image([(0x1000, 0x06000000, 0x1000)])
        with self.assertRaises((ValueError, RecursionError, struct.error, IndexError)):
            census.walk(ram, 0x1000, limit=50)


class Compare(unittest.TestCase):
    def frame(self, colour=0x0001):
        return [colour] * (fbdiff.W * fbdiff.H)

    def test_identical(self):
        r, _ = fbdiff.compare(self.frame(), self.frame(), 0x0001)
        self.assertEqual(r["exact"], fbdiff.W * fbdiff.H)
        self.assertEqual(r["coverage_mismatch"], 0)

    def test_coverage_and_colour(self):
        a, b = self.frame(), self.frame()
        a[5] = 0xF801                       # red drawn only on the reference
        a[6], b[6] = 0x07C1, 0x0FC1         # green 31 vs a neighbour colour
        r, _ = fbdiff.compare(a, b, 0x0001, [("box", (0, 0, 8, 1))])
        self.assertEqual(r["coverage_mismatch"], 1)
        self.assertEqual(r["boxes"]["box"]["coverage_mismatch"], 1)
        self.assertEqual(r["max_channel_delta"], 1)

    def test_block_metric_cancels_ordered_dither(self):
        a, b = self.frame(0x8421), self.frame(0x8421)
        for y in range(4):
            for x in range(4):
                if (x + y) % 2:
                    b[y * fbdiff.W + x] = 0x8C63   # +1 in each channel
                else:
                    b[y * fbdiff.W + x] = 0x7BDF   # -1 in each channel
        r, _ = fbdiff.compare(a, b, 0x0001, [("b", (0, 0, 4, 4))])
        self.assertEqual(r["boxes"]["b"]["max_channel_delta"], 1)
        self.assertEqual(r["boxes"]["b"]["block4_mean_abs"], 0)


class Sdk(unittest.TestCase):
    def test_game_inventory_and_compat_layer(self):
        names = sdk.game_entries()
        self.assertEqual(len(names), 52)
        self.assertIn("osSpTaskStartGo", names)
        self.assertTrue(all(n.startswith("os") for n in names))
        self.assertEqual(len(set(names) & sdk.compat_layer()), 31)

    def test_definition_scan(self):
        with tempfile.TemporaryDirectory() as tmp:
            Path(tmp, "a.cpp").write_text(
                "void osSendMesg(RDRAM_ARG PTR(OSMesgQueue) q, OSMesg m, s32 f) {\n}\n"
                "s32 osRecvMesg(RDRAM_ARG PTR(OSMesgQueue), PTR(OSMesg), s32);\n"
                "extern \"C\" void osAiSetFrequency_recomp(uint8_t* rdram, recomp_context* ctx) {}\n")
            found = sdk.definitions(Path(tmp))
            self.assertIn("osSendMesg", found)
            self.assertNotIn("osRecvMesg", found)        # a declaration
            self.assertNotIn("osAiSetFrequency", found)  # only a recomp wrapper
            self.assertEqual(sdk.recomp_wrappers(Path(tmp)), {"osAiSetFrequency"})


COMPLETE = {"rsp_broke": True, "rsp_halted": True, "rdp_fullsyncs": 1, "rdp_pending_words": 0}


class Reference(unittest.TestCase):
    """Negative controls: a comparison needs a complete reference from the same run."""

    def test_complete_receipt_passes(self):
        runner.check_reference(dict(COMPLETE))

    def test_incomplete_receipts_fail(self):
        for key, bad in (("rsp_broke", False), ("rsp_halted", False), ("rdp_fullsyncs", 0),
                         ("rdp_pending_words", 2)):
            with self.subTest(key=key), self.assertRaises(SystemExit):
                runner.check_reference({**COMPLETE, key: bad})
        for key in COMPLETE:
            with self.subTest(missing=key), self.assertRaises(SystemExit):
                runner.check_reference({k: v for k, v in COMPLETE.items() if k != key})

    def test_harness_lines_are_parsed(self):
        info = runner.numbers("sp_status 00000203 broke 1 pc 0A4\nrdp_commands 106 fullsync 1\n"
                              "halted 1 pending_words 0\ntask_ms 1.5\n")
        self.assertEqual({k: info[k] for k in COMPLETE}, COMPLETE)

    def test_stale_reference_is_never_compared(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp)
            for name in ("lle_fb.rgba5551", "rt64_fb.rgba5551", "rt64_fb_diff.png", "results.json"):
                (out / name).write_bytes(b"\0\1" * 76800)
            results = {"renderers": {"rt64": {}}}
            runs = [("rt64", [], "rt64_fb")]
            self.assertFalse(runner.compare_to_reference(out, results, runs))
            self.assertNotIn("versus_reference", results["renderers"]["rt64"])
            runner.clear_outputs(out)
            self.assertEqual(sorted(p.name for p in out.iterdir()), [])

    def test_missing_reference_framebuffer_fails(self):
        with tempfile.TemporaryDirectory() as tmp:
            with self.assertRaises(SystemExit):
                runner.compare_to_reference(Path(tmp), {"renderers": {"lle": {}}}, [("lle", [], "lle_fb")])

    def test_rom_must_be_the_clean_image(self):
        with tempfile.TemporaryDirectory() as tmp:
            fake = Path(tmp) / "fake.z64"
            fake.write_bytes(bytes(1024))
            with self.assertRaises(SystemExit):
                runner.rom_digest(fake)


class Namespace(unittest.TestCase):
    """Loading the Delta XII helpers must not change which modules the rest of
    `make test` imports (a shadowed tools/census.py broke the toolchain tests)."""

    def test_canonical_census_still_resolves(self):
        import importlib.util
        import sys
        load("delta12_namespace_run", D12 / "run.py")
        for entry in sys.path:
            self.assertNotIn("experiments/delta12", entry.replace("\\", "/"))
        loaded = sys.modules.get("census")
        if loaded is not None:
            self.assertEqual(Path(loaded.__file__).resolve(), ROOT / "tools/census.py")
        spec = importlib.util.find_spec("census")
        self.assertIsNotNone(spec)
        self.assertEqual(Path(spec.origin).resolve(), ROOT / "tools/census.py")


class Recorded(unittest.TestCase):
    def test_results_are_consistent(self):
        r = json.loads((D12 / "results.json").read_text())
        self.assertTrue(r["rom"])
        self.assertEqual(r["command_kinds"], len(r["counts"]))
        self.assertEqual(r["commands"], sum(r["counts"].values()))
        runner.check_reference(r["renderers"]["lle"])
        layout = load("delta12_layout", ROOT / "tools/layout.py")
        self.assertEqual(r["rom_sha256"], layout.SHA)
        self.assertEqual(r["renderers"]["rt64"]["gbi"], "F3DEX LowP=1 NoN=0 ReJ=1")
        for name in ("rt64", "libultraship"):
            v = r["renderers"][name]["versus_reference"]
            self.assertEqual(v["pixels"], 76800)
            self.assertLessEqual(v["exact"] + v["coverage_mismatch"], v["pixels"])

    def test_frame_uses_every_kind_the_emitters_and_static_lists_name(self):
        # The two static lists (ROM data, not readable here) add these kinds.
        static_lists = {0x03, 0xB6, 0xB7, 0xBB, 0xBC, 0xBA, 0xED, 0xFC, 0xB9, 0xF8, 0xFA, 0xE7,
                        0xB8, 0xFF, 0xF7, 0xF6}
        names = {census.NAMES[op] for op in emitter_opcodes() | static_lists}
        r = json.loads((D12 / "results.json").read_text())
        self.assertEqual(names, set(r["counts"]))


@unittest.skipUnless(can_link_i386(), "needs an i386 static C library (gcc-multilib)")
class FrameGenerator(unittest.TestCase):
    def test_media_free_frame(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp)
            subprocess.run(["python3", str(D12 / "frame/build.py"), "--out", str(out)],
                           check=True, capture_output=True)
            ram, task = census.load(out)
            # Without the ROM the task's static fields are zero; the patch fills these.
            self.assertEqual(task[3], 0xD0)                  # boot size from two symbols
            self.assertEqual(task[12], 0x80291C20)           # list slot 0
            self.assertEqual(task[13], 576)                  # command bytes
            stream, counts = census.census(ram, task)
            ops = {w0 >> 24 for _, _, w0, _ in stream}
            self.assertEqual(ops, emitter_opcodes())
            self.assertEqual(counts["G_VTX"], 3)
            self.assertEqual(counts["G_TEXRECT"], 1)
            self.assertEqual(stream[0][2:], (0xBC000406, 0x00300000))  # patched framebuffer
            # First quad (untextured, shaded): console-layout vertex words.
            vtx = next(w1 for _, _, w0, w1 in stream if w0 >> 24 == 0x04)
            w = struct.unpack_from("<4I", ram, vtx & 0x3FFFFF)
            self.assertEqual(w[0], ((-300 & 0xFFFF) << 16) | (-200 & 0xFFFF))
            self.assertEqual(w[1] >> 16, 256)
            self.assertEqual(w[3], 0xFF0000FF)


if __name__ == "__main__":
    unittest.main()
