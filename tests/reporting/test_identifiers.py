"""The recorded names agree with the source, and porting them is unambiguous."""
import contextlib
import io
import re
import tempfile
import unittest
from pathlib import Path

import rename_identifiers
from layout import rows


class IdentifierTests(unittest.TestCase):
    # Rows evidenced by an SDK table may be library data that only the SDK objects use.
    def test_recorded_names_are_used_and_evidenced(self):
        text = "\n".join(p.read_text() for p in Path("src").rglob("*.[ch]"))
        words = set(re.findall(r"\w+", text))
        for r in rename_identifiers.table():
            if not r["evidence"].startswith("config/sdk_"):
                self.assertTrue(r["name"] in words, r)
            self.assertTrue(Path(r["evidence"]).is_file(), r)

    def test_corrections_name_current_functions(self):
        manifest = {(r["scope"], r["start"]): r["name"] for r in rows("config/functions.tsv")}
        last = {}
        for r in rows("config/semantic-corrections.tsv"):
            last[r["scope"], r["start"]] = r["name"]
            self.assertNotEqual(r["previous"], r["name"])
        for key, name in last.items():
            self.assertEqual(manifest[key], name)

    def test_unreferenced_table_follows_the_manifest(self):
        manifest = {(r["scope"], r["start"]): r["name"] for r in rows("config/functions.tsv")}
        table = rows("docs/campaigns/sigma/sigma8/unreferenced.tsv")
        self.assertGreater(len(table), 300)
        for r in table:
            self.assertEqual(manifest[r["scope"], r["start"]], r["name"])

    def port(self, text, stage="resident", file="probe.c"):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp, "overlays", stage, file)
            path.parent.mkdir(parents=True)
            path.write_text(text)
            rename_identifiers.port([path], rename_identifiers.table(), True)
            return path.read_text()

    def test_port_moves_functions_and_globals(self):
        self.assertEqual(self.port("func_80015E44(); D_8009A590 = 1;"), "random_seed(); pi_active_transfer = 1;")

    def test_port_leaves_other_addresses_and_stages_alone(self):
        self.assertEqual(self.port("func_802ECE30(); D_8009FFFF;"), "func_802ECE30(); D_8009FFFF;")
        self.assertEqual(self.port("func_802ECE30();", "bridge"), "bridge_start_delayed_track();")

    def test_port_keeps_a_table_that_starts_on_another_object(self):
        code = "extern Actor *field_802C1BB8[];"
        self.assertEqual(self.port(code, file="character_spawn.c"), code)
        self.assertEqual(self.port(code), "extern Actor *draw_node_cursor[];")

    def test_port_names_bare_labels_unless_the_file_defines_them(self):
        self.assertEqual(self.port("func_8008B120(1); func_8005EF5C();"), "osViBlack(1); effect_create_actor();")
        code = "static int func_8005EF5C(void);\nint n(void) { return func_8005EF5C(); }"
        self.assertEqual(self.port(code), code)

    def test_port_keeps_file_names(self):
        self.assertEqual(self.port('#include "text_format.h"\nint n = text_format();'),
                         '#include "text_format.h"\nint n = _Printf();')
        self.assertEqual(self.port("text_format.h declares text_format.", file="notes.md"),
                         "text_format.h declares _Printf.")

    def test_port_keeps_a_second_view(self):
        code = "extern int field_800A1730;\nextern short D_800A1730[];\nint n(void) { return field_800A1730; }"
        self.assertEqual(self.port(code), code.replace("field_800A1730", "sound_descriptors"))
        header = next(p.name for p in sorted(Path("src").rglob("*.h")) if "draw_node_cursor" in p.read_text())
        code = f'#include "{header}"\nextern int D_802C1BB8;'
        self.assertEqual(self.port(code), code)
        self.assertEqual(self.port(f'#include "{header}"\nfield_802C1BB8++;'), f'#include "{header}"\ndraw_node_cursor++;')

    def test_port_changes_nothing_in_the_current_tree(self):
        with contextlib.redirect_stdout(io.StringIO()) as shown:
            rename_identifiers.port(["src", "native", "tools/traces"], rename_identifiers.table(), False)
        self.assertNotIn("changed", shown.getvalue())

    def test_applying_the_table_again_changes_nothing(self):
        with contextlib.redirect_stdout(io.StringIO()) as shown:
            rename_identifiers.apply_globals(rename_identifiers.global_names(rename_identifiers.table()), False)
        self.assertTrue(shown.getvalue().startswith("0 source files"), shown.getvalue())

    def test_second_spelling_yields_to_an_included_header(self):
        """The header keeps the name, however far away its include is."""
        files = {
            "src/view.h": "extern int field_80012345;\n",
            "src/outer.h": '#include "view.h"\n',
            "src/loop.h": '#include "loop.h"\n#include "outer.h"\n',
            "src/direct.c": '#include "view.h"\nextern short D_80012345;\nint a(void) { return D_80012345; }\n',
            "src/indirect.c": '#include "loop.h"\nextern short D_80012345;\nint b(void) { return D_80012345; }\n',
            "src/apart.c": "extern short D_80012345;\nint c(void) { return D_80012345; }\n",
            "src/same.c": '#include "outer.h"\nint d(void) { return field_80012345; }\n',
            "config/symbols.ld": "D_80012345 = 0x80012345;\nfield_80012345 = 0x80012345;\n",
        }
        with tempfile.TemporaryDirectory() as tmp, contextlib.chdir(tmp):
            for name, text in files.items():
                Path(name).parent.mkdir(exist_ok=True)
                Path(name).write_text(text)
            with contextlib.redirect_stdout(io.StringIO()) as shown:
                rename_identifiers.apply_globals({("global", "80012345"): "sample_level"}, True)
            result = {name: Path(name).read_text() for name in files}
        self.assertEqual(result["src/view.h"], "extern int sample_level;\n")
        self.assertEqual(result["src/direct.c"], files["src/direct.c"])
        self.assertEqual(result["src/indirect.c"], files["src/indirect.c"])
        self.assertEqual(result["src/apart.c"], files["src/apart.c"].replace("D_80012345", "sample_level"))
        self.assertEqual(result["src/same.c"], files["src/same.c"].replace("field_80012345", "sample_level"))
        self.assertEqual(result["config/symbols.ld"], "sample_level = 0x80012345;\nD_80012345 = 0x80012345;\n")
        self.assertIn("D_80012345: src/direct.c src/indirect.c", shown.getvalue())


if __name__ == "__main__":
    unittest.main()
