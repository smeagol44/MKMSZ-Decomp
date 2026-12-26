"""Operation Delta XI: `make test` in shards, so CI can run them on separate runners.

The shards partition the tests `make test` discovers (`unittest discover -s tests` with
tools/ on the path). The toolchain and matching packages each get a runner.
The `other` shard holds the rest, including any package added later and any module that fails to import. No test
can fall between them, and each keeps the order `make test` gives it.

    PYTHONPATH=tools python3 tools/ci_tests.py --shard toolchain
    PYTHONPATH=tools python3 tools/ci_tests.py --list
"""

import argparse
from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
# `python -m unittest` puts the working directory, the repository root, first on the path,
# so test modules can import `tests.…`. Mirror it.
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))
NAMED = {"toolchain": ("toolchain",), "matching": ("matching",)}
SHARDS = (*NAMED, "other")


def discover(start=ROOT / "tests"):
    """Every test `make test` runs, in its order."""
    out = []

    def walk(s):
        for t in s:
            if isinstance(t, unittest.TestSuite):
                walk(t)
            else:
                out.append(t)
    walk(unittest.defaultTestLoader.discover(str(start)))
    return out


def package(test):
    """The top-level test package of a test, or of the module that failed to load."""
    name = test.id()
    if name.startswith("unittest.loader._FailedTest."):
        name = name[len("unittest.loader._FailedTest."):]
    return name.split(".", 1)[0]


def shard_of(test):
    pkg = package(test)
    for shard, packages in NAMED.items():
        if pkg in packages and not test.id().startswith("unittest.loader."):
            return shard
    return "other"


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    group = ap.add_mutually_exclusive_group(required=True)
    group.add_argument("--shard", choices=SHARDS)
    group.add_argument("--list", action="store_true", help="count the tests of each shard")
    args = ap.parse_args(argv)
    tests = discover()
    if args.list:
        for s in SHARDS:
            print(f"{s}: {sum(shard_of(t) == s for t in tests)}")
        print(f"all: {len(tests)}")
        return 0
    chosen = [t for t in tests if shard_of(t) == args.shard]
    print(f"shard {args.shard}: {len(chosen)} of the {len(tests)} tests make test discovers", flush=True)
    result = unittest.TextTestRunner(verbosity=2).run(unittest.TestSuite(chosen))
    return 0 if result.wasSuccessful() and chosen else 1


if __name__ == "__main__":
    sys.exit(main())
