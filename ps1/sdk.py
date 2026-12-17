"""Compare relocation-masked signatures at aligned, unique payload locations."""

import json
import re
import sys
from pathlib import Path


def locate(data, signature):
    parts = signature.split()
    if (
        len(parts) < 32
        or len(parts) % 4
        or any(x != "??" and not re.fullmatch("[0-9a-fA-F]{2}", x) for x in parts)
    ):
        return
    # Search on the longest fixed run, verify the full masked pattern.
    chunks = signature.split("??")
    anchor = max(chunks, key=lambda x: len(x.split()))
    if len(anchor.split()) < 8:
        return
    offset = len(signature[: signature.index(anchor)].split())
    pattern = bytes.fromhex(anchor)
    pos, hit = -1, None
    while (pos := data.find(pattern, pos + 1)) >= 0:
        start = pos - offset
        if start < 0 or start % 4 or start + len(parts) > len(data):
            continue
        if all(x == "??" or int(x, 16) == data[start + i] for i, x in enumerate(parts)):
            if hit is not None:
                return
            hit = start
    return hit


def scan(exe, root):
    data = exe.read_bytes()[2048:]
    for folder in sorted(root.iterdir()):
        if not folder.name.isdigit():
            continue
        starts, covered, crt = set(), set(), []
        for file in sorted(folder.glob("*.json")):
            for record in json.loads(file.read_text()):
                sig = record.get("sig", "")
                start = locate(data, sig)
                if start is None:
                    continue
                starts.add(start)
                covered.update(range(start, start + len(sig.split())))
                if start == 0x80E68:
                    crt.append(file.name)
        print(folder.name, len(starts), len(covered), *crt)


if __name__ == "__main__":
    scan(*map(Path, sys.argv[1:]))
