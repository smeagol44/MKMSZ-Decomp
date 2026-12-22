"""Exercise the installed binary. Require actual frames and a GPU capture."""
from pathlib import Path
import struct
import subprocess
import sys

from pacing import analyze

exe = Path(sys.argv[1]).resolve()
out = Path(sys.argv[2])
out.mkdir(parents=True, exist_ok=True)
for mode in ("overlay", "clean"):
    log, png = out / (mode + ".csv"), out / (mode + ".png")
    args = [str(exe), "--replay", "--fps", "60", "--log", str(log), "--capture", str(png)]
    if mode == "clean":
        args.extend(["--no-overlay", "--latest"])
    for path in (log, png):
        path.unlink(missing_ok=True)
    subprocess.run(args, check=True, timeout=60)
    analyze(log, replay=True)
    data = png.read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n" or min(struct.unpack(">II", data[16:24])) < 360:
        raise RuntimeError("invalid GPU capture")
    print(mode, len(data), "PNG bytes")
