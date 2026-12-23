"""Write a patched copy of native/ for the Aurora V reference build.

The copy lives under the build directory beside links to the repository
trees that the native generators read. The repository is not modified.

    python3 experiments/delta14/prepare.py build/delta14-v/tree
    cmake -S experiments/delta14 -B build/delta14-v -G Ninja \\
        -DNATIVE_DIR=$PWD/build/delta14-v/tree/native -DAURORA_V=ON
"""
import os
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
PATCH = Path(__file__).resolve().parent / "aurora-v.patch"
LINKS = ("src", "config", "docs", "tools")


def main():
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    tree = Path(sys.argv[1]).resolve()
    if ROOT in tree.parents and not str(tree.relative_to(ROOT)).startswith("build"):
        raise SystemExit("write the copy under build/")
    if tree.exists():
        shutil.rmtree(tree)
    tree.mkdir(parents=True)
    # Fresh timestamps: a build directory must not treat stale objects as
    # current after the copy is regenerated.
    shutil.copytree(ROOT / "native", tree / "native", copy_function=shutil.copy)
    for name in LINKS:
        os.symlink(ROOT / name, tree / name, target_is_directory=True)
    # Inside a checkout, git apply would resolve paths against the
    # enclosing repository. Stop discovery at the copy.
    env = dict(os.environ, GIT_CEILING_DIRECTORIES=str(tree.parent))
    for extra in (["--check"], []):
        subprocess.run(["git", "apply", *extra, str(PATCH)], cwd=tree, env=env, check=True)
    print(tree / "native")


if __name__ == "__main__":
    main()
