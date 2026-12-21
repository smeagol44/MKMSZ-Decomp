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

    def test_debug_switch_at_resident_call_target(self):
        # Synthetic scheduling fixture. Use the real call label and table VMA
        # with independent synthetic destinations. No game source is needed.
        from dataclasses import replace
        from struct import pack
        from layout import digest
        from switch_data import for_row, verify
        tables = for_row(dict(scope="global", start="8000322C", end="8000339C"))
        name, pc = "func_8000322C", 0x8000322C
        self.src.write_text("""float func_8000322C(float x, float *p, unsigned n)
{
    float y;
    switch (n) {
    case 0:
        y = *p;
        y *= x;
        return y + x;
    case 1: case 3: return x * x;
    case 2: return x + x;
    case 4: return -x;
    case 5: return x / x;
    default: return 0;
    }
}
""")
        # One extra nop in case 0 moves every later destination, including
        # the shared cases. Check both layouts independently.
        for flags, length, offsets in (
            ((), 96, (32, 48, 56, 48, 64, 72)),
            (("-g",), 100, (32, 52, 60, 52, 68, 76)),
        ):
            with self.subTest(flags=flags):
                body = dict(native.compile_unit("trial", "-O2", self.src, tables=tables, unit_flags=flags))[name]
                code = native.link(name, body, pc, "", "-O2", tables=tables)
                self.assertEqual(len(code), length)
                self.assertEqual(code[36:40] == bytes(4), "-g" in flags)
                data = pack(">6I", *(pc + off for off in offsets))
                spec = replace(tables[0], site=pc + 24, sha256=digest(data))
                self.assertEqual(verify(self.root / name, pc, code, (spec,)), [(spec, data)])
        with (self.root / (name + ".elf")).open("rb") as f:
            elf = ELFFile(f)
            self.assertEqual(elf.get_section_by_name(".rodata")["sh_addr"], 0x800A9FB8)
            self.assertFalse(any(s.name.startswith(".debug") or s.name == ".line" for s in elf.iter_sections()))
        with self.assertRaises(ValueError):
            verify(self.root / name, pc, code, tables)
        self.src.write_text("const int extra = 7;\n" + self.src.read_text())
        body = dict(native.compile_unit("trial", "-O2", self.src, tables=tables, unit_flags=("-g",)))[name]
        with self.assertRaisesRegex(ValueError, "unexpected data"):
            native.link(name, body, pc, "", "-O2", tables=tables)

    def test_debug_switch_integration_guard(self):
        import workpkg
        from switch_data import for_row
        meta = dict(scope="global", start="8000322C", end="8000339C", compiler="gcc",
                    unit="debug_probe", name="probe", profile="gcc2 -g", package_sha256="target")
        gcc, _ = workpkg.compiler_for("global", int(meta["start"], 16), tables=for_row(meta))
        self.assertIn("gcc2 -g", gcc["alternates"])
        target = dict(sha256="target")
        (self.root / "config").mkdir()
        (self.root / native.DEBUG_UNITS).write_text("unit\n")
        catalog = self.root / "config/switches.tsv"
        catalog.write_bytes(Path("config/switches.tsv").read_bytes())
        self.assertIn("switch tables", workpkg.compatible(self.root, [], meta, target))
        meta["debug_tables"] = workpkg.debug_tables(Path("."), meta)
        self.assertIn("lacks", workpkg.compatible(self.root, [], meta, target))
        (self.root / "tools").mkdir()
        (self.root / "tools/native.py").write_bytes(Path("tools/native.py").read_bytes())
        self.assertIsNone(workpkg.compatible(self.root, [], meta, target))
        catalog.write_text(catalog.read_text().replace("800A9FB8", "800A9FBC"))
        self.assertIn("switch tables", workpkg.compatible(self.root, [], meta, target))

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
        for path in (repo / "config/functions.tsv", repo / native.DEBUG_UNITS, repo / native.ido_bss.CONFIG,
                     repo / native.IDO_MUL_CONFIG, repo / "config/gcc_swap_units.tsv"):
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
