#!/usr/bin/env python3
"""Pack an installed Linux build into an AppImage. Needs mksquashfs.

    python3 absolute-zero/package/appimage.py INSTALLED MAKE_ICON OUT.AppImage [--source OUT.tar]

--source also writes the source that the license of libfuse asks for. Publish
it next to the AppImage. licenses/AppImage-runtime.txt explains it.

INSTALLED is the folder that `cmake --install` wrote. contents.py refuses any
file that is not on its list, so nothing that lies around can be published.
"""
import argparse
import hashlib
import io
import os
from pathlib import Path
import shutil
import subprocess
import tarfile
from tempfile import TemporaryDirectory
import urllib.request

from contents import check

ROOT = Path(__file__).resolve().parents[1]
# The static program in front of the file system image. MIT, with libfuse
# (LGPL 2.1) and permissive libraries inside, which it names itself. A tagged
# release, so the digest stays valid. See licenses/AppImage-runtime.txt.
RUNTIME = "https://github.com/AppImage/type2-runtime/releases/download/20251108/runtime-x86_64"
RUNTIME_SHA256 = "2fca8b443c92510f1483a883f60061ad09b46b978b2631c807cd873a47ec260d"
# Its corresponding source: the runtime with its libfuse patch and build
# scripts, and the two libraries that those scripts download by these digests.
SOURCES = {
    "type2-runtime-20251108.tar.gz": (
        "https://codeload.github.com/AppImage/type2-runtime/tar.gz/refs/tags/20251108",
        "4c4f6df4647c9f01f871d7edd3716d8aeeffda9d22ffbebe3fccd95a6ab52c95"),
    "fuse-3.15.0.tar.xz": (
        "https://github.com/libfuse/libfuse/releases/download/fuse-3.15.0/fuse-3.15.0.tar.xz",
        "70589cfd5e1cff7ccd6ac91c86c01be340b227285c5e200baa284e401eea2ca0"),
    "squashfuse-0.5.2.tar.gz": (
        "https://github.com/vasi/squashfuse/archive/0.5.2.tar.gz",
        "db0238c5981dabbd80ee09ae15387f390091668ca060a7bc38047912491443d3"),
}
NOTICES = ("AppImage-runtime.txt", "LGPL-2.1.txt")
NAME = "absolute-zero"


def download(url, digest, path=None):
    data = path.read_bytes() if path else urllib.request.urlopen(url, timeout=60).read()
    if hashlib.sha256(data).hexdigest() != digest:
        raise SystemExit(f"Unexpected digest: {path or url}")
    return data


def write_source(output):
    files = {name: download(*where) for name, where in SOURCES.items()}
    for name in NOTICES:
        files[name] = (ROOT / "package/licenses" / name).read_bytes()
    with tarfile.open(output, "w") as archive:
        for name, data in sorted(files.items()):
            entry = tarfile.TarInfo(f"AppImage-runtime-source/{name}")
            entry.size = len(data)
            archive.addfile(entry, io.BytesIO(data))


def layout(installed, icon_tool, root):
    check(installed)
    home, share = root / "usr/lib" / NAME, root / "usr/share"
    shutil.copytree(installed, home)
    for name in NOTICES:
        shutil.copyfile(ROOT / "package/licenses" / name, home / "licenses" / name)
    (root / "usr/bin").mkdir()
    (root / "usr/bin" / NAME).symlink_to(f"../lib/{NAME}/{NAME}")
    icons = share / "icons/hicolor"
    for size in (48, 128, 256, 512):
        icon = icons / f"{size}x{size}/apps/{NAME}.png"
        icon.parent.mkdir(parents=True)
        subprocess.run([icon_tool.resolve(), icon, str(size)], check=True)
    vector = icons / f"scalable/apps/{NAME}.svg"
    vector.parent.mkdir(parents=True)
    shutil.copyfile(ROOT / "assets/Absolute-Zero.svg", vector)
    (share / "applications").mkdir()
    shutil.copyfile(ROOT / f"package/{NAME}.desktop", share / f"applications/{NAME}.desktop")
    # What the AppImage format looks for in the top folder.
    (root / "AppRun").symlink_to(f"usr/bin/{NAME}")
    (root / f"{NAME}.desktop").symlink_to(f"usr/share/applications/{NAME}.desktop")
    shutil.copyfile(icons / f"256x256/apps/{NAME}.png", root / f"{NAME}.png")
    (root / ".DirIcon").symlink_to(f"{NAME}.png")
    for path in [root, *root.rglob("*")]:
        if not path.is_symlink():
            path.chmod(0o755 if path.is_dir() or path.name == NAME else 0o644)


def main():
    cli = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    cli.add_argument("installed", type=Path)
    cli.add_argument("make_icon", type=Path)
    cli.add_argument("output", type=Path)
    cli.add_argument("--runtime", type=Path, help="use this copy of the runtime instead of downloading it")
    cli.add_argument("--source", type=Path, help="write the runtime's corresponding source here")
    args = cli.parse_args()
    head = download(RUNTIME, RUNTIME_SHA256, args.runtime)
    if args.source:
        write_source(args.source)
    with TemporaryDirectory() as folder:
        root, image = Path(folder) / "AppDir", Path(folder) / "image"
        root.mkdir()
        layout(args.installed, args.make_icon, root)
        env = dict(os.environ)
        env.setdefault("SOURCE_DATE_EPOCH", "0")
        subprocess.run(["mksquashfs", root, image, "-root-owned", "-noappend", "-no-progress", "-quiet",
                        "-comp", "zstd"], check=True, env=env)
        args.output.write_bytes(head + image.read_bytes())
    args.output.chmod(0o755)
    print(args.output.name, args.output.stat().st_size, "bytes",
          hashlib.sha256(args.output.read_bytes()).hexdigest())


if __name__ == "__main__":
    main()
