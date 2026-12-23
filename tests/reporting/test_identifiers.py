"""The recorded names agree with the source, and porting them is unambiguous."""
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


if __name__ == "__main__":
    unittest.main()
