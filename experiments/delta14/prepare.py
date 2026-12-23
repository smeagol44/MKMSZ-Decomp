"""Write a patched copy of native/ for the Aurora V reference build.

The copy lives in a scratch directory beside links to the repository trees
that the native generators read. The repository is not modified.

    python3 experiments/delta14/prepare.py build/delta14-v/tree
    cmake -S experiments/delta14 -B build/delta14-v -G Ninja \\
        -DNATIVE_DIR=$PWD/build/delta14-v/tree/native -DAURORA_V=ON

The output must be a new path or a directory that this script wrote before,
which it marks with a .delta14-scratch file. Anything else is refused and
left untouched, as is an output that is itself a symbolic link. Inside the
repository the output must be under build/.

aurora-v.patch is against native/ at 5d3e198 (Aurora IV). base_state()
says whether the files it touches are still that base, already carry the
patch, or have moved on. The copy is written only from the base.
"""
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
PATCH = Path(__file__).resolve().parent / "aurora-v.patch"
LINKS = ("src", "config", "docs", "tools")
MARK = ".delta14-scratch"
BASE = "5d3e198"


def touched(patch=PATCH):
    """(path, preimage blob prefix, postimage blob prefix) for each file."""
    out = []
    path = None
    for line in patch.read_text().splitlines():
        if line.startswith("diff --git "):
            path = line.split(" b/", 1)[1]
        m = re.match(r"index ([0-9a-f]+)\.\.([0-9a-f]+)", line)
        if m and path:
            out.append((path, m.group(1), m.group(2)))
            path = None
    return out


def blob(path):
    if not path.is_file():
        return "0000000"
    return subprocess.run(["git", "hash-object", "--no-filters", str(path)], check=True,
                          capture_output=True, text=True).stdout.strip()


def base_state(root=ROOT):
    """'base', 'applied' or 'moved' for root/native against the patch."""
    states = set()
    for path, before, after in touched():
        digest = blob(root / path)
        if digest.startswith(before):
            states.add("base")
        elif digest.startswith(after):
            states.add("applied")
        else:
            states.add("moved")
    return states.pop() if len(states) == 1 else "moved"


def new_files(patch=PATCH):
    """Contents of the files the patch creates, by path."""
    files = {}
    lines = patch.read_text().splitlines()
    for i, line in enumerate(lines):
        if line.startswith("new file mode"):
            path = lines[i - 1].split(" b/", 1)[1]
            body = []
            for text in lines[i + 1:]:
                if text.startswith("diff --git "):
                    break
                if text.startswith("+") and not text.startswith("+++"):
                    body.append(text[1:])
            files[path] = "\n".join(body) + "\n"
    return files


def scratch(path):
    """The output directory, or SystemExit if it may not be replaced."""
    given = Path(os.path.abspath(path))
    if given.is_symlink():
        raise SystemExit(f"refusing {given}: it is a symbolic link")
    tree = given.resolve()
    if tree == ROOT or tree in ROOT.parents:
        raise SystemExit(f"refusing {tree}: it contains the repository")
    if ROOT in tree.parents and tree.relative_to(ROOT).parts[0] != "build":
        raise SystemExit(f"refusing {tree}: inside the repository, write the copy under build/")
    if tree.exists() and not (tree.is_dir() and (tree / MARK).is_file()):
        raise SystemExit(f"refusing {tree}: it exists and is not a {MARK} scratch tree")
    return tree


def main():
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    tree = scratch(sys.argv[1])
    state = base_state()
    if state != "base":
        raise SystemExit(f"native/ is {state}: aurora-v.patch applies to native/ at {BASE} only")
    if tree.exists():
        shutil.rmtree(tree)
    tree.mkdir(parents=True)
    (tree / MARK).write_text("Written by experiments/delta14/prepare.py. Safe to delete.\n")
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
