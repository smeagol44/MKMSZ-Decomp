"""Original fixtures for scoped external storage diagnostics."""

from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

from source_audit import audit, link_labels, new_signatures


class ObjectAuditTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.symbols = self.root / "symbols.ld"
        self.symbols.write_text("flag = 0x80001000;\n")

    def scan(self, units):
        manifest, files = [], []
        for unit, scopes, declarations in units:
            path = self.root / (unit + ".c")
            files.append(path)
            code = declarations + "\n"
            for scope in scopes:
                name = unit + "_" + scope
                manifest.append(dict(unit=unit, scope=scope, name=name, compiler="gcc"))
                code += f"void {name}(void) {{}}\n"
            path.write_text(code)
        return audit(files, manifest, self.root)

    def test_resident_alias_across_scopes_and_header_deduplication(self):
        self.symbols.write_text("/* ignored = 0x80002000; */\nflag = 0x80001000;\n"
                                "alias = 0x80001000;\n")
        (self.root / "probe.h").write_text("typedef signed char Mode; extern Mode flag;\n")
        result = self.scan([("a", ["global"], '#include "probe.h"'),
                            ("b", ["overlay_a"], '#include "probe.h"'),
                            ("c", ["overlay_b"], "extern unsigned char alias;")])
        self.assertEqual(result["external_object_groups"], 1)
        group = result["object_review"]["global/80001000"]
        self.assertEqual(set(group), {"s8", "u8"})
        self.assertEqual(len(group["s8"]), 1)
        self.assertIn("flag @ ", group["s8"][0])
        self.assertIn("alias @ ", group["u8"][0])

    def test_scoped_overlay_equal_addresses_and_ambiguous_unit(self):
        for scope in ("overlay_a", "overlay_b"):
            (self.root / (scope + ".ld")).write_text("slot = 0x802F0010;\n")
        result = self.scan([("a", ["overlay_a"], "extern int slot;"),
                            ("b", ["overlay_b"], "extern int *slot;"),
                            ("c", ["overlay_a", "overlay_b"],
                             "extern float slot; extern int flag; extern int unknown;")])
        self.assertEqual(result["external_object_groups"], 3)
        self.assertFalse(result["object_review"])
        self.assertEqual(set(result["unresolved_objects"]), {"slot", "unknown"})

    def test_aliased_array_and_new_shape_only(self):
        def scan(decl):
            return self.scan([("a", ["global"], "typedef unsigned short Row[4]; extern Row flag;"),
                              ("b", ["global"], decl)])
        first = scan("extern unsigned short flag[];")
        second = scan("extern short flag[];")
        moved = scan("\nextern short flag[];")
        third = scan("extern int *flag;")
        key = "global/80001000"
        self.assertFalse(first["object_review"])
        self.assertEqual(new_signatures(first, second, "object_review"),
                         {key: ["array(s16)", "array(u16)"]})
        self.assertEqual(new_signatures(moved, third, "object_review"), {key: ["ptr"]})
        self.assertFalse(new_signatures(second, moved, "object_review"))
        self.assertFalse(new_signatures(second, first, "object_review"))

    def test_local_label_wins_and_function_alias_is_excluded(self):
        (self.root / "overlay_a.ld").write_text("flag = 0x802F1000;\n")
        result = self.scan([("a", ["global"], "extern int flag;"),
                            ("b", ["overlay_a"], "extern float flag;"),
                            ("c", ["global"], "typedef void Callback(void); extern Callback flag;")])
        self.assertEqual(result["external_object_groups"], 2)
        self.assertFalse(result["object_review"])

    def test_cli_rejects_added_conflict_and_reads_legacy_report(self):
        config, src = self.root / "config", self.root / "src"
        config.mkdir()
        src.mkdir()
        (config / "symbols.ld").write_text(self.symbols.read_text())
        (config / "functions.tsv").write_text(
            "scope\tunit\tname\tcompiler\nglobal\ta\tred\tgcc\nglobal\tb\tblue\tgcc\n")
        (src / "a.c").write_text("extern int flag; void red(void) {}")
        (src / "b.c").write_text("extern int flag; void blue(void) {}")
        script = Path(__file__).resolve().parents[2] / "tools/source_audit.py"
        command = [sys.executable, script]
        options = dict(cwd=self.root, text=True, capture_output=True)
        subprocess.run(command, check=True, **options)
        baseline = self.root / "previous.json"
        (self.root / "build/source-audit.json").rename(baseline)
        (src / "b.c").write_text("extern int *flag; void blue(void) {}")
        command.extend(["--against", baseline])
        changed = subprocess.run(command, **options)
        self.assertNotEqual(changed.returncode, 0)
        self.assertIn("global/80001000", changed.stderr)
        baseline.write_text('{"signature_review": {}}')
        old = subprocess.run(command, check=True, **options)
        self.assertIn("no object baseline", old.stdout)

    def test_unsupported_or_contradictory_linker_statements(self):
        for assignment in ("flag = base + 4;", "flag = 0x80002000;"):
            self.symbols.write_text("flag = 0x80001000;\n" + assignment)
            with self.assertRaises(ValueError):
                link_labels(self.symbols)
