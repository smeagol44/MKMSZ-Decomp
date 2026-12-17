"""Synthetic cc1 line-label fixture. No game data or package inputs."""
import json
import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from elftools.elf.elffile import ELFFile

import native
from layout import SIZE, layout

SOURCE = """float probe(float x, float *p)
{
    float y = *p;
    y *= x;
    return y + x;
}
"""
# lwc1, [nop], mul.s, jr, add.s. Pin both results independently of the build.
PLAIN = bytes.fromhex("c4a00000 460c0002 03e00008 460c0000")
DEBUG = bytes.fromhex("c4a00000 00000000 460c0002 03e00008 460c0000")
PC = 0x80001004


class DebugProfileTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.src = self.root / "probe.c"
        self.src.write_text(SOURCE)
        out = patch.object(native, "OUT", self.root)
        out.start()
        self.addCleanup(out.stop)

    def compile(self, unit):
        body = dict(native.compile_unit(unit, "-O2", self.src))["probe"]
        return native.link("probe", body, PC, "", "-O2")

    def test_line_labels_and_text_only(self):
        with patch.dict(native.UNIT_FLAGS, debug_probe=["-g"]):
            self.assertEqual(self.compile("ordinary_probe"), PLAIN)
            self.assertEqual(self.compile("debug_probe"), DEBUG)
            assembly = (self.root / "probe.s").read_text()
            self.assertEqual(assembly, (self.root / "debug_probe.s").read_text())
            self.assertIn(".L_LC", assembly)
            for ext in (".o", ".elf"):
                with (self.root / ("probe" + ext)).open("rb") as f:
                    names = {s.name for s in ELFFile(f).iter_sections()}
                sections = {n for n in names if n.startswith(".debug") or n == ".line"}
                if ext == ".o":
                    self.assertTrue({".debug", ".line"} <= sections)
                else:
                    self.assertFalse(sections)
            self.assertEqual(self.compile("ordinary_probe"), PLAIN)

    def test_reject_non_code_and_multiple_functions(self):
        with patch.dict(native.UNIT_FLAGS, debug_probe=["-g"]):
            for decl in ("int data = 1;", "int common;", "static int zero;", "const int table[] = {3};",
                         r'asm(".section .unexpected\n.word 1\n.previous");'):
                self.src.write_text(decl + "\n" + SOURCE)
                with self.subTest(decl=decl), self.assertRaisesRegex(ValueError, "data placement"):
                    self.compile("debug_probe")
            self.src.write_text(SOURCE + "int other(void) { return 1; }\n")
            with self.assertRaisesRegex(ValueError, "one GCC function"):
                self.compile("debug_probe")

    def test_text_relocations_survive_debug_discard(self):
        self.src.write_text("extern float debug_profile_scale;\n" + SOURCE.replace("*p;", "debug_profile_scale;"))
        with patch.dict(native.UNIT_FLAGS, debug_probe=["-g"]):
            body = dict(native.compile_unit("debug_probe", "-O2", self.src))["probe"]
            code = native.link("probe", body, PC, "debug_profile_scale = 0x80012344;\n", "-O2")
            self.assertEqual(code, bytes.fromhex("3c018001 c4202344") + DEBUG[4:])

    def test_debug_rejects_switch_placement(self):
        import workpkg
        from switch_data import Table

        table = Table("global", PC + 4, 0x8011F004, 2, "0" * 64)
        info = dict(scope="global", start=f"{PC:08X}", end=f"{PC + len(DEBUG):08X}",
                    unit="debug_probe", compiler="gcc", name="probe", key=f"global_{PC:08X}")
        gcc, _ = workpkg.compiler_for("global", PC, tables=(table,))
        self.assertEqual(gcc["name"], "gcc2")
        self.assertNotIn("gcc2 -g", gcc["alternates"])
        with patch("switch_data.catalog", return_value=(table,)):
            code, error = workpkg.build_trial(info, self.src, "probe", "gcc2 -g")
            self.assertIsNone(code)
            self.assertIn("switch tables", error)
            with patch.object(native, "records", return_value=[info]), patch.dict(native.UNIT_FLAGS, debug_probe=["-g"]):
                with self.assertRaisesRegex(ValueError, "switch tables"):
                    list(native.compile_all())
        with self.assertRaisesRegex(ValueError, "switch tables"):
            native.link("probe", native.DebugAssembly(""), PC, "", "-O2", tables=(table,))

        # A previously exact debug match can encounter a newly catalogued site.
        (self.root / "config").mkdir()
        (self.root / native.DEBUG_UNITS).write_text("unit\n")
        (self.root / "config/switches.tsv").write_text(f"scope\tsite\nglobal\t{table.site:08X}\n")
        meta = dict(info, profile="gcc2 -g", package_sha256="target")
        target = dict(sha256="target")
        self.assertIn("switch tables", workpkg.compatible(self.root, [], meta, target))
        self.assertIsNone(workpkg.compatible(self.root, [], dict(meta, profile="gcc2"), target))

    def test_package_through_maintained_build(self):
        # workpkg and build set different process-wide Rabbitizer defaults.
        # Keep test discovery from importing workpkg ahead of build.
        import workpkg

        region = next(r for r in layout()[0] if r.name == "global")
        offset = region.start + PC - region.vma
        image = bytearray(SIZE)
        image[offset:offset + len(DEBUG)] = DEBUG
        plan = [dict(scope="global", entry=f"{PC:08X}", bytes=str(len(DEBUG)), family="probe", role="primary")]
        census = workpkg.fake_census(self.root / "census", plan)
        files, manifest = workpkg.build_package(bytes(image), plan, "probe", census=census,
                                               live_drafts=None, allow_prior_match=True)
        target, = manifest["functions"]
        key = target["key"]
        archive = self.root / "probe.tar.gz"
        workpkg.write_archive(files, archive)
        package, _ = workpkg.verify(archive, self.root / "unpacked")
        info, _ = workpkg.target_of(package, key)
        self.assertEqual(info["compiler"]["name"], "gcc2")
        self.assertIn("gcc2 -g", info["compiler"]["alternates"])
        plain = workpkg.attempt(package, key, self.src, name="probe", quiet=True)
        self.assertEqual(plain["score"], 1)
        state = self.root / "state"
        rec = workpkg.attempt(package, key, self.src, name="probe", profile="gcc2 -g",
                              state=state, owner="test", unit="debug_profile_probe", quiet=True)
        self.assertTrue(rec["exact"], rec)
        meta = json.loads((state / key / "match.json").read_text())
        self.assertEqual((meta["compiler"], meta["profile"]), ("gcc", "gcc2 -g"))
        self.assertIn("lacks", workpkg.compatible(self.root, [], meta, target))
        self.assertIn("inconsistent", workpkg.compatible(self.root, [], dict(meta, compiler="ido"), target))

        # Give the disposable clone an empty manifest. No real function needs
        # to stay unclaimed at the synthetic address for this test to work.
        repo = self.root / "repo"
        subprocess.run(["git", "clone", "-q", "--shared", ".", repo], check=True)
        for path in (repo / "config/functions.tsv", repo / native.DEBUG_UNITS):
            path.write_text(path.read_text().splitlines()[0] + "\n")
        (repo / "config/matches.sha256").write_text("")
        subprocess.run(["git", "-c", "user.name=test", "-c", "user.email=test@example.invalid",
                        "commit", "-qam", "Empty synthetic manifest"], cwd=repo, check=True)
        result = workpkg.integrate(package, state, repo, base="HEAD", run_tests=False, fetch=False)
        subprocess.run(["git", "checkout", "-q", result["commit"]], cwd=repo, check=True)
        self.assertIn(meta["unit"], (repo / native.DEBUG_UNITS).read_text().splitlines())
        script = "import native; (row, code), = native.compile_all(); print(code.hex())"
        env = dict(os.environ, PYTHONPATH="tools", MK_GCC=str(native.GCC))
        code = subprocess.check_output([sys.executable, "-c", script], cwd=repo, env=env, text=True)
        self.assertEqual(bytes.fromhex(code), DEBUG)
