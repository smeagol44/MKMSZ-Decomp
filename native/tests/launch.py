"""Host IO regression. Optionally replay a privately supplied image on Linux."""
import argparse
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory


def main():
    cli = argparse.ArgumentParser()
    cli.add_argument("test", type=Path)
    cli.add_argument("--installed", type=Path)
    cli.add_argument("--rom", type=Path)
    args = cli.parse_args()
    if bool(args.installed) != bool(args.rom) or (args.rom and not sys.platform.startswith("linux")):
        cli.error("supply --installed and --rom together on Linux for the XDG isolation check")
    with TemporaryDirectory() as root:
        folder = Path(root) / "AbsoluteZero" / "Aurora"
        folder.mkdir(parents=True)
        subprocess.run([args.test.resolve()], cwd=folder, check=True)
        path = folder / "campaign.sav"
        if list(folder.iterdir()) != [path] or path.read_bytes() != bytes([2]) * 2048:
            raise RuntimeError("failed replacement changed the previous save or left another file")
        if args.installed:
            before = path.stat()
            env = dict(os.environ, XDG_DATA_HOME=root)
            subprocess.run([args.installed.resolve(), "--rom", args.rom.resolve(), "--tour",
                            "--compact", "--fps", "0"], cwd=root, env=env, check=True)
            after = path.stat()
            if (not os.path.samestat(before, after) or before.st_mtime_ns != after.st_mtime_ns
                    or path.read_bytes() != bytes([2]) * 2048 or list(folder.iterdir()) != [path]):
                raise RuntimeError("reference replay changed a campaign save")
            print("Installed reference replay preserved the existing file, timestamp and bytes")


if __name__ == "__main__":
    main()
