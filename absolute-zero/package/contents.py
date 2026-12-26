#!/usr/bin/env python3
"""Check that an installed build holds exactly the files that may be published.

    python3 absolute-zero/package/contents.py INSTALLED
"""
from pathlib import Path
import sys

COMMON = {"RUN.md", "licenses/LibYAML.txt", "licenses/SDL.txt", "licenses/ImGui.txt", "licenses/NanoSVG.txt", "licenses/MbedTLS.txt",
          *(f"licenses/Font-{face}.txt" for face in ("Roman", "Italic", "Block", "Plain", "Story", "Clear"))}
LINUX = COMMON | {"absolute-zero", "libSDL3.so.0"}
WINDOWS = COMMON | {"absolute-zero.exe", "SDL3.dll"}


def check(folder):
    found = {p.relative_to(folder).as_posix() for p in folder.rglob("*") if not p.is_dir()}
    files = WINDOWS if "absolute-zero.exe" in found else LINUX
    if found != files:
        raise SystemExit(f"Unexpected package contents: extra {sorted(found - files)}, missing {sorted(files - found)}")
    if files is WINDOWS:
        # The ZIP must run without a separately installed Visual C++ runtime.
        for name in ("absolute-zero.exe", "SDL3.dll"):
            if b"vcruntime" in (folder / name).read_bytes().lower():
                raise SystemExit(f"{name} needs the Visual C++ runtime")
    elif b"org.freedesktop.portal.FileChooser" not in (folder / "libSDL3.so.0").read_bytes():
        # SDL leaves this out without a word when the D-Bus headers are missing.
        raise SystemExit("SDL was built without the desktop's file dialog")
    return files


if __name__ == "__main__":
    print(*sorted(check(Path(sys.argv[1]))), sep="\n")
