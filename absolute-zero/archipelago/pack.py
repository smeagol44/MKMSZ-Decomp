#!/usr/bin/env python3
"""Pack the Archipelago world into mkmsz.apworld, without an Archipelago installation.

The result holds the same files and manifest as Archipelago's own "Build APWorlds" (tests/check_world.py compares them),
and the same input gives the same bytes."""
import argparse
import json
from pathlib import Path
import zipfile

HERE = Path(__file__).resolve().parent
WORLD = HERE / 'world' / 'mkmsz'
# The packaging scheme of worlds/Files.py in Archipelago 0.6.7 and 0.6.8.
SCHEME = {'version': 7, 'compatible_version': 7}


def files():
    return sorted(p for p in WORLD.rglob('*') if p.is_file() and '__pycache__' not in p.parts and p.suffix != '.pyc')


def manifest():
    return {**json.loads((WORLD / 'archipelago.json').read_text(encoding='utf-8')), **SCHEME}


def pack(target):
    target.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(target, 'w') as archive:
        for path in files():
            name = path.relative_to(WORLD.parent).as_posix()
            data = json.dumps(manifest()).encode() if path.name == 'archipelago.json' else path.read_bytes().replace(b'\r\n', b'\n')
            info = zipfile.ZipInfo(name, (1997, 10, 1, 0, 0, 0))
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o644 << 16
            archive.writestr(info, data, compresslevel=9)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('target', nargs='?', type=Path, default=Path('mkmsz.apworld'))
    target = parser.parse_args().target
    if target.name != 'mkmsz.apworld':
        parser.error('Archipelago looks for the folder with the name of the file, so it has to be mkmsz.apworld')
    pack(target)
    print(target)


if __name__ == '__main__':
    main()
