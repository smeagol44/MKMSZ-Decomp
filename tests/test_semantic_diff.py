"""A descriptive name must not create extra definition or binary credit."""
from hashlib import sha256
from pathlib import Path
import tempfile
import unittest

from semantic_diff import compare
from semantics import historical_digests, identity
from source_audit import audit


class RecoveryTests(unittest.TestCase):
    def setUp(self):
        self.old = dict(scope="overlay_fire", name="func_802ECE30", start="802ECE30",
                        end="802ECE40", unit="fire", compiler="gcc")
        self.new = dict(self.old, name="fire_initialize")
        self.key = identity(self.old)
        self.changes = {self.key: dict(self.new, previous=self.old["name"], sha256="a")}

    def measure(self, before, after):
        return compare({self.key: (self.old, "a", before)},
                       {self.key: (self.new, "a", after)}, self.changes)[self.key]

    def test_caller_migrations_and_neutral_imports(self):
        caller = dict(self.old, scope="global", name="dispatch")
        old = {self.key: (self.old, "a", "void func_802ECE30(void) {}"),
               identity(caller): (caller, "b", "func_802ECE30(); func_802ECE30();")}
        new = {self.key: (self.new, "a", "void fire_initialize(void) {}"),
               identity(caller): (caller, "b", "fire_initialize(); func_802ECE30();")}
        result = compare(old, new, self.changes)
        self.assertEqual(result[self.key], (16, True, False))
        self.assertEqual(result[identity(caller)], (16, False, False))

    def test_changed_parameter_or_string_is_still_a_change(self):
        for before, after in [('int x', 'int timer'), ('"func_802ECE30"', '"fire_initialize"'),
                              ('func_802ECE30_count', 'fire_initialize_count')]:
            self.assertEqual(self.measure(before, after), (16, True, True))

    def test_reject_unverified_inputs(self):
        old = {self.key: (self.old, "a", "")}
        for row, digest, changes in [(self.new, "b", self.changes),
                                     (dict(self.new, compiler="ido"), "a", self.changes),
                                     (dict(self.new, scope="overlay_earth"), "a", self.changes),
                                     (self.new, "a", {})]:
            with self.assertRaises(ValueError):
                compare(old, {identity(row): (row, digest, "")}, changes)

    def test_equal_numeric_labels_have_distinct_owners(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / "symbols.ld").write_text("")
            manifest, paths = [], []
            for bank in ("fire", "earth"):
                paths.append(root / (bank + ".c"))
                paths[-1].write_text("void func_802ECE30(void) {}\n")
                manifest.append(dict(self.old, scope="overlay_" + bank, unit=bank))
            self.assertEqual(audit(paths, manifest, root)["address_named"], 2)

    def test_full_pre_ix_digest_prefix(self):
        # git show ee878e8:config/matches.sha256 | sha256sum
        self.assertEqual(sha256(b"".join(historical_digests()[:2108])).hexdigest(),
                         "11feec808e771d565e96437a8b8dbb9bcce3eae055c7cee05a7d028002c600e3")
