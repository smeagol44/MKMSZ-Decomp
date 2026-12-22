"""Delta XI: the CI shards of make test cover every test exactly once."""

import tempfile
from pathlib import Path
import unittest

import ci_tests


class ShardTests(unittest.TestCase):
    def test_the_shards_partition_make_test(self):
        tests = ci_tests.discover()
        ids = [t.id() for t in tests]
        by_shard = {s: [t.id() for t in tests if ci_tests.shard_of(t) == s] for s in ci_tests.SHARDS}
        self.assertEqual(sorted(i for v in by_shard.values() for i in v), sorted(ids))
        self.assertTrue(all(by_shard.values()), "a shard is empty")
        self.assertTrue(all(i.startswith("toolchain.") for i in by_shard["toolchain"]))
        self.assertFalse(any(i.startswith("toolchain.") for i in by_shard["other"]))

    def test_new_packages_and_import_failures_land_in_other(self):
        with tempfile.TemporaryDirectory() as d:
            for pkg, body in (("brand_new", "import unittest\nclass T(unittest.TestCase):\n def test_x(self): pass\n"),
                              ("toolchain", "import missing_module_xyz\n")):
                (Path(d) / pkg).mkdir()
                (Path(d) / pkg / "__init__.py").write_text("")
                (Path(d) / pkg / "test_a.py").write_text(body)
            tests = ci_tests.discover(Path(d))
            self.assertEqual(len(tests), 2)
            self.assertEqual({ci_tests.shard_of(t) for t in tests}, {"other"})


if __name__ == "__main__":
    unittest.main()
