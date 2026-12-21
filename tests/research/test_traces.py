"""Keep cross-domain imports and probe discovery working without private media."""
from importlib import import_module
from pathlib import Path
import unittest

from traces import catalog


class TraceTests(unittest.TestCase):
    def test_probe_catalog(self):
        paths = set(Path("tools/traces").rglob("trace_*.py"))
        self.assertTrue(paths)
        for name, module in catalog().items():
            with self.subTest(name=name):
                path = Path(import_module(module).__file__).relative_to(Path.cwd())
                self.assertEqual(path.stem, "trace_" + name)
                paths.remove(path)
        self.assertFalse(paths)
