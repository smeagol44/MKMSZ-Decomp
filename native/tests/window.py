"""Exercise the installed binary. Require actual frames and a GPU capture."""
import csv
from pathlib import Path
import struct
import subprocess
import sys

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
    with log.open(newline="") as f:
        rows = list(csv.DictReader(f))
    if len(rows) < 2 or rows[-1]["digest"] != "a7755c63" or rows[-1]["tick"] != "90":
        raise RuntimeError(f"incomplete {mode} replay")
    prev = 0
    for i, row in enumerate(rows):
        t = int(row["submit_ns"])
        if (t <= prev or int(row["interval_ns"]) != (t-prev if i else 0)
                or int(row["tick"]) != int(row["sample_ns"]) * 30 // 10**9
                or int(row["late"]) or not 0 <= float(row["alpha"]) < 1):
            raise RuntimeError(f"invalid {mode} pacing row {i}")
        prev = t
    data = png.read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n" or min(struct.unpack(">II", data[16:24])) < 360:
        raise RuntimeError("invalid GPU capture")
    print(mode, len(rows), "frames,", len(data), "PNG bytes")
