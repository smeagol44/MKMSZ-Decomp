#!/usr/bin/env python3
"""Delta XII renderer comparison: one game graphics task, three renderers.

1. Builds the task with the game's own display-list emitters (frame/build.py).
2. Runs each renderer whose harness is given: the low-level reference
   (cxd4 + paraLLEl-RDP), RT64 and libultraship.
3. Compares each framebuffer with the reference and writes results.json,
   PNG images and difference images into the output directory.

Everything it writes is local and private when --rom is used: the RDRAM image
holds the resident ROM image. Commit only results.json, which holds counts.

  python3 experiments/delta12/run.py --rom "$ROM" --out build/delta12/run \
      --lle build/delta12/lle/lle_task --rt64 build/delta12/rt64/rt64_task \
      --lus build/delta12/lus/lus_task --lus-shaders build/delta12/lus/shaders
"""
import argparse
import hashlib
import platform
import json
import os
import re
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE / "frame"))
sys.path.insert(0, str(HERE / "compare"))
import census  # noqa: E402
import fbdiff  # noqa: E402
import fbimage  # noqa: E402

# Screen boxes of the four objects in framegen.c's scene, one pixel inside.
BOXES = [("shaded", (12, 20, 128, 140)), ("ci8", (152, 20, 248, 120)),
         ("ci4", (184, 136, 296, 228)), ("rect", (40, 160, 104, 224))]


def run(cmd, env=None):
    result = subprocess.run(cmd, capture_output=True, text=True, env=env, stdin=subprocess.DEVNULL)
    if result.returncode:
        raise SystemExit(f"{cmd[0]} failed ({result.returncode}):\n{result.stdout}\n{result.stderr}")
    return result.stdout


def numbers(text):
    out = {}
    for key in ("first_frame_ms", "mean_frame_ms", "task_ms", "rdp_commands"):
        m = re.search(rf"^{key} ([0-9.]+)", text, re.M)
        if m:
            out[key] = float(m[1])
    m = re.search(r"^gbi (.*)$", text, re.M)
    if m:
        out["gbi"] = m[1]
    m = re.search(r"^sp_status ([0-9A-F]+) broke (\d)", text, re.M)
    if m:
        out["rsp_broke"] = m[2] == "1"
    m = re.search(r"^lists (\d+) commands (\d+) rewritten (\d+) vertices (\d+) segment_words_dropped (\d+)", text, re.M)
    if m:
        out["adapter"] = dict(zip(("lists", "commands", "rewritten", "vertices", "segment_words_dropped"),
                                  map(int, m.groups())))
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--rom", type=Path, help="clean USA Rev. 0 big-endian image (read only)")
    ap.add_argument("--out", type=Path, default=Path("build/delta12/run"))
    ap.add_argument("--lle", type=Path)
    ap.add_argument("--rt64", type=Path)
    ap.add_argument("--lus", type=Path)
    ap.add_argument("--lus-shaders", type=Path)
    ap.add_argument("--frames", type=int, default=30)
    args = ap.parse_args()
    out = args.out.resolve()
    frame = out / "frame"
    cmd = [sys.executable, str(HERE / "frame/build.py"), "--out", str(frame)]
    if args.rom:
        cmd += ["--rom", str(args.rom)]
    run(cmd)
    ram, task = census.load(frame)
    _, counts = census.census(ram, task)
    results = {"rom": bool(args.rom), "task_bytes": task[13], "command_kinds": len(counts),
               "commands": sum(counts.values()), "counts": counts, "renderers": {},
               "task": [f"{w:08X}" for w in task],
               "rdram_sha256": hashlib.sha256((frame / "rdram.bin").read_bytes()).hexdigest(),
               "host": {"machine": platform.machine(), "system": platform.system(),
                        "note": os.environ.get("DELTA12_HOST_NOTE", "")}}
    if not args.rom:
        print("No ROM: the task has no microcode or static lists; only the census is meaningful.")
    env = dict(os.environ)
    runs = []
    if args.lle and args.rom:
        runs.append(("lle", [str(args.lle), str(frame / "rdram.bin"), str(frame / "task.txt"), str(out)], "lle_fb"))
    if args.rt64 and args.rom:
        runs.append(("rt64", [str(args.rt64), str(frame / "rdram.bin"), str(frame / "task.txt"), str(out),
                              str(args.frames)], "rt64_fb"))
    if args.lus and args.rom:
        runs.append(("libultraship", [str(args.lus), str(frame / "rdram.bin"), str(frame / "task.txt"), str(out),
                                      str(args.lus_shaders), str(args.frames)], "lus_fb"))
    for name, command, stem in runs:
        info = numbers(run(command, env))
        fb = out / f"{stem}.rgba5551"
        info["framebuffer_sha256"] = hashlib.sha256(fb.read_bytes()).hexdigest()
        fbimage.save(fbimage.decode(fb.read_bytes()), out / f"{stem}.png", 2)
        results["renderers"][name] = info
    reference = out / "lle_fb.rgba5551"
    if reference.exists():
        ref = fbdiff.pixels(reference)
        for name, _, stem in runs:
            if name == "lle":
                continue
            comparison, diff = fbdiff.compare(ref, fbdiff.pixels(out / f"{stem}.rgba5551"), 0x0001, BOXES)
            results["renderers"][name]["versus_reference"] = comparison
            try:
                from PIL import Image
                img = Image.new("RGB", (fbdiff.W, fbdiff.H))
                img.putdata(diff)
                img.resize((fbdiff.W * 2, fbdiff.H * 2), Image.NEAREST).save(out / f"{stem}_diff.png")
            except ImportError:
                pass
    (out / "results.json").write_text(json.dumps(results, indent=1, sort_keys=True) + "\n")
    print(json.dumps({k: v for k, v in results.items() if k != "counts"}, indent=1, sort_keys=True))


if __name__ == "__main__":
    main()
