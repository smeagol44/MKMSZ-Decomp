"""Synthetic and digest-only checks. No game images required."""
import hashlib
import os
import struct
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

import build
from layout import BASE, DELTA, Region, SIZE, layout, partition, read_rom
from native import compile_all, records
from ports import candidates, rank
from sdk import locate


class LayoutTest(unittest.TestCase):
    def test_no_holes(self):
        regions, table = layout()
        self.assertEqual(sum(r.end-r.start for r in regions), SIZE)
        self.assertEqual(len(table), 172*12)
        self.assertEqual(table[:28*12], bytes(28*12))
        self.assertEqual(struct.unpack_from(">III", table, 0x92*12), (0, 0, 0))
        self.assertEqual(sum(r.end-r.start for r in regions if r.role in ("asm", "cpu")), 811908)
        self.assertEqual(sum(r.vma == BASE for r in regions), 8)
        self.assertEqual(0x1000+DELTA, 0x80000400)

    def test_bad_partition(self):
        for boundary in (3, 5):
            with self.assertRaises(ValueError):
                partition([Region(0, 4, "cpu", "a"), Region(boundary, 8, "cpu", "b")], 0, 8)

    def test_identity(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp)/"input"
            path.write_bytes(bytes(SIZE))
            with self.assertRaisesRegex(ValueError, "NMYE"):
                read_rom(path)

    def test_difference(self):
        for block in (b"abcE", b"abc", b"abcde"):
            with self.assertRaisesRegex(ValueError, "0000100"):
                build.compare(block, b"abcd", 4096)


class ToolchainTest(unittest.TestCase):
    def test_c_relocations(self):
        expected = dict(reversed(line.split()) for line in Path("config/matches.sha256").read_text().splitlines())
        actual = {}
        # Delta XI: the same compile and link of every match, on every core.
        for r, data in compile_all(jobs=os.cpu_count() or 2):
            key = r["scope"]+"/"+r["name"]
            if r["status"] == "match":
                self.assertEqual(len(data), int(r["end"], 16)-int(r["start"], 16), key)
                actual[key] = hashlib.sha256(data).hexdigest()
        self.assertEqual(actual, expected)

    def test_synthetic_overlay_link(self):
        # Same VMA, different file offsets. A synthetic C replacement only affects A.
        words = [0x24020003, 0x1440FFFE, 0, 0x03E00008, 0]
        data = struct.pack(">5I", *words)
        a = Region(0xB4FC0, 0xB4FD4, "cpu", "overlay_a")
        b = Region(0xB4FD4, 0xB4FE8, "cpu", "overlay_b")
        with tempfile.TemporaryDirectory() as tmp, patch.object(build, "OUT", Path(tmp)):
            # Use distinct LMAs for entry and the two test overlays.
            start = Region(0x1000, 0x1050, "asm", "startup")
            replacement = Path(tmp)/"compiled.bin"
            replacement.write_bytes(struct.pack(">I", 0x24020007))
            build.assemble([start, a, b], bytes(a.start)+data+data,
                           {("overlay_a", BASE): (4, replacement)}, {})
            self.assertEqual((Path(tmp)/"overlay_a.bin").read_bytes(), replacement.read_bytes()+data[4:])
            self.assertEqual((Path(tmp)/"overlay_b.bin").read_bytes(), data)

    def test_nonmatching_fallback(self):
        row = dict(records()[0], status="nonmatch")
        with tempfile.TemporaryDirectory() as tmp, patch.object(build, "OUT", Path(tmp)), \
             patch.object(build, "compile_all", return_value=[(row, b"bad")]):
            self.assertFalse(build.c_report(bytes(0xB4FC0)))
            row["status"] = "match"
            with self.assertRaises(ValueError):
                build.c_report(bytes(0xB4FC0))


class ResearchTest(unittest.TestCase):
    def test_signature_relocations(self):
        data = b"abcdeFGHIJKLmnOP"
        image = bytes(4096)+data
        self.assertEqual(locate(image, data[:-2]+b"zz", {12: 65535}), ["80000400"])
        self.assertFalse(locate(image, data[:-3]+b"zzz", {12: 65535}))

    def test_no_forced_pair(self):
        self.assertFalse(list(rank({1:"abcdefghij", 2:"uvwxyzabcd"}, {3:"abcdefghij", 4:"abcdefghij"})))

    def test_no_return(self):
        self.assertFalse(candidates((0x24020001,)*16, BASE, set()))
