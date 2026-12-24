"""The engine, the application and the console build stay apart. No media."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

import boundaries

ROOT = Path(__file__).resolve().parents[2]


class BoundaryTests(unittest.TestCase):
    def test_the_repository_keeps_them(self):
        self.assertEqual(boundaries.breaches(), [])

    def test_each_rule_finds_a_breach(self):
        cases = {
            "byward/execution/a.c": ('#include "../../absolute-zero/game/stage.h"\n', "outside the engine"),
            "byward/execution/b.c": ("#include <byward/stage.h>\n", "no public header"),
            "byward/include/byward/c.h": ("enum { START = 0x8002e1fc };\n", "an address"),
            "byward/lift/d.py": ("x = 1  # fine\ny = 'overlay of the Temple stage'\n", "names the game"),
            "byward/audio/e.c": ("void f(void) { animation_advance(); }\n", "a function of the game"),
            "absolute-zero/game/f.c": ('#include "../../byward/include/byward/machine.h"\n', "reaches into"),
            "absolute-zero/game/g.py": ('run("byward/audio/mixer.c")\n', "instead of the engine's interface"),
            "src/n64/h.c": ('#include "byward/machine.h"\n', "console build"),
            "Makefile": ("all:\n\tcmake -S absolute-zero/\n", "console build"),
        }
        allowed = {
            "byward/audio/x.c": "/* wess_tick_service, 80085B6C in MKMSZ */\n#include <byward/wess.h>\n",
            "absolute-zero/game/y.c": "#include <byward/machine.h>\nenum { START = 0x8002e1fc };\n",
            "absolute-zero/lift/derive/z.py": 'SOURCES = ["byward/audio/sequencer.c"]\n',
        }
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            subprocess.run(["git", "init", "-q", root], check=True)
            (root / "config").mkdir()
            shutil.copy(ROOT / "config/functions.tsv", root / "config")
            for name in ("machine.h", "wess.h"):
                (root / "byward/include/byward").mkdir(parents=True, exist_ok=True)
                (root / "byward/include/byward" / name).write_text("")
            for name, text in [*((n, t) for n, (t, _) in cases.items()), *allowed.items()]:
                (root / name).parent.mkdir(parents=True, exist_ok=True)
                (root / name).write_text(text)
            found = boundaries.breaches(root)
        self.assertEqual({line.split(":")[0] for line in found}, set(cases), found)
        for name, (_, words) in cases.items():
            self.assertTrue(any(line.startswith(name) and words in line for line in found), (name, found))


if __name__ == "__main__":
    unittest.main()
