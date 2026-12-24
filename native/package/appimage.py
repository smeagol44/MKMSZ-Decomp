#!/usr/bin/env python3
"""Pack an installed Linux build into an AppImage. Needs mksquashfs.

    python3 native/package/appimage.py INSTALLED MAKE_ICON OUT.AppImage

INSTALLED is the folder that `cmake --install` wrote. Every file in it must
be on the list below, so nothing that lies around there can be published.
"""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory
import urllib.request

ROOT = Path(__file__).resolve().parents[1]
# The static program in front of the file system image. MIT, with its own
# notices inside. A tagged release, so the digest stays valid.
RUNTIME = "https://github.com/AppImage/type2-runtime/releases/download/20251108/runtime-x86_64"
RUNTIME_SHA256 = "2fca8b443c92510f1483a883f60061ad09b46b978b2631c807cd873a47ec260d"
FILES = {"absolute-zero", "libSDL3.so.0", "RUN.md", "licenses/SDL.txt", "licenses/ImGui.txt",
         "licenses/NanoSVG.txt", "licenses/Barlow.txt"}
NAME = "absolute-zero"


def runtime(path):
    data = path.read_bytes() if path else urllib.request.urlopen(RUNTIME, timeout=60).read()
    if hashlib.sha256(data).hexdigest() != RUNTIME_SHA256:
        raise SystemExit("The AppImage runtime has an unexpected digest")
    return data


def layout(installed, icon_tool, root):
    found = {p.relative_to(installed).as_posix() for p in installed.rglob("*") if not p.is_dir()}
    if found != FILES:
        raise SystemExit(f"Unexpected package contents: extra {sorted(found - FILES)}, missing {sorted(FILES - found)}")
    home, share = root / "usr/lib" / NAME, root / "usr/share"
    shutil.copytree(installed, home)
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
    args = cli.parse_args()
    head = runtime(args.runtime)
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
