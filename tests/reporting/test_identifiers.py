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

    def port(self, text, stage="resident"):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp, "overlays", stage, "probe.c")
            path.parent.mkdir(parents=True)
            path.write_text(text)
            rename_identifiers.port([path], rename_identifiers.table(), True)
            return path.read_text()

    def test_port_moves_functions_and_globals(self):
        self.assertEqual(self.port("func_80015E44(); D_8009A590 = 1;"), "random_seed(); pi_active_transfer = 1;")

    def test_port_leaves_other_addresses_and_stages_alone(self):
        self.assertEqual(self.port("func_802ECE30(); D_8009FFFF;"), "func_802ECE30(); D_8009FFFF;")
        self.assertEqual(self.port("func_802ECE30();", "bridge"), "bridge_start_delayed_track();")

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
