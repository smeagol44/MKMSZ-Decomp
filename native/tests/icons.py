"""Check the icon files that make_icon writes, without an image library."""
from pathlib import Path
import struct
import subprocess
import sys
from tempfile import TemporaryDirectory

SIZES = [16, 20, 24, 32, 40, 48, 64, 128, 256]

with TemporaryDirectory() as folder:
    ico, png = Path(folder) / "a.ico", Path(folder) / "a.png"
    tool = Path(sys.argv[1]).resolve()
    subprocess.run([tool, ico], check=True)
    subprocess.run([tool, png, "128"], check=True)
    if struct.unpack(">8sI4sII", png.read_bytes()[:24]) != (b"\x89PNG\r\n\x1a\n", 13, b"IHDR", 128, 128):
        raise SystemExit("bad PNG header")
    data = ico.read_bytes()
    if struct.unpack_from("<HHH", data) != (0, 1, len(SIZES)):
        raise SystemExit("bad icon header")
    end = 6 + 16 * len(SIZES)
    for i, side in enumerate(SIZES):
        w, h, _, _, planes, bits, size, at = struct.unpack_from("<BBBBHHII", data, 6 + 16 * i)
        if (w or 256, h or 256, planes, bits, at) != (side, side, 1, 32, end):
            raise SystemExit(f"bad entry {i}")
        if struct.unpack_from("<Iii", data, at) != (40, side, 2 * side):
            raise SystemExit(f"bad bitmap {i}")
        pixels = [data[at + 40 + 4 * j: at + 44 + 4 * j] for j in range(side * side)]
        off = max((abs(a - b) for p in pixels if p[3] == 255 for a, b in zip(p, b"\xf6\xdf\x00")), default=None)
        area = sum(p[3] for p in pixels) / 255 / side ** 2
        # The mark's own cyan, up to rounding, on a clear ground. The smallest
        # sizes have no solid pixel because the lines are too thin.
        if (off is None and side >= 48) or (off or 0) > 3 or not .15 < area < .35:
            raise SystemExit(f"unexpected picture at {side}: color off by {off}, area {area:.3f}")
        if any(p[3] for p in (pixels[0], pixels[side - 1], pixels[-1])):
            raise SystemExit(f"corners are not clear at {side}")
        end = at + size
    if end != len(data):
        raise SystemExit("trailing data")
print("Icon sizes, colors and transparency passed")
