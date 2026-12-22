"""Reproduce Echo I's virtual-clock cases and compare scheduling delays. No device required."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parent
DIGEST = "9c18254abf6722b95aa782fcd310bd95f6bcf147da66beb77ce32ca90673ffc6"


def check_rom(path):
    image = path.read_bytes()
    if hashlib.sha256(image).hexdigest() != DIGEST:
        raise SystemExit("Expected clean USA Rev. 0 big-endian image")
    if image[0x947C80:0x947C88] != b"SN64" + (2).to_bytes(4, "big"):
        raise SystemExit("Unexpected header")
    print("Verified SN64 and following word 2 at 0x947C80 (static check only)")


def run(binary, strategy, fps, jitter, ppm, ticks, tmp):
    env = dict(os.environ, ECHO_JITTER=str(jitter), ECHO_TICKS=str(ticks))
    with tempfile.TemporaryDirectory(dir=tmp) as out:
        subprocess.run([binary, strategy, str(fps), str(ppm), out], env=env, check=True)
        subprocess.run([sys.executable, "-I", ROOT / "tools/analyze.py", out],
                       check=True, stdout=subprocess.DEVNULL)
        return json.loads((Path(out) / "metrics.json").read_text())


def compare(tmp):
    binary = tmp / "model"
    source = (ROOT / "src/echo_model.c").read_text()
    token = "const int64_t latency = 2 * ECHO_SPT;"
    if source.count(token) != 1:
        raise SystemExit("Review the model's latency definition")
    cases = {}
    for line in (ROOT / "evidence/runs.jsonl").read_text().splitlines():
        record = json.loads(line)
        if record["metrics"]["harness"] == "model":
            cases[record["case"]] = record["metrics"]
    if len(cases) != 33:
        raise SystemExit("Expected 33 distinct model cases")
    failures = []
    for delay in (2, 1, 0):
        variant = tmp / "model.c"
        variant.write_text(source.replace(token, token.replace("2 *", f"{delay} *")))
        subprocess.run([os.getenv("CC", "cc"), "-std=c11", "-D_DEFAULT_SOURCE", "-O2",
                        "-Isrc", variant, "src/echo_game.c", "src/echo_mixer.c",
                        "src/echo_io.c", "-lm", "-o", binary], cwd=ROOT, check=True)
        if delay == 2:
            for name, expected in cases.items():
                group = name.split("/")[0]
                drift = group == "drift_model_1000ppm"
                actual = run(binary, expected["strategy"], expected["fps"],
                             0 if group == "model_j0" else 0.3, 1000 if drift else 0,
                             1800 if drift else 0, tmp)
                for key in ("expected", "observed", "lost", "duplicated", "unknown",
                            "late_count", "same_tick_split", "underrun_frames"):
                    if actual[key] != expected[key]:
                        failures.append((name, key, actual[key], expected[key]))
                for key in ("pair_spacing_all", "pair_spacing_steady"):
                    if actual[key]["max_frames"] != expected[key]["max_frames"]:
                        failures.append((name, key))
            print("Checked counts and frame-spacing maxima for 33 model cases")
        for fps in (30, 60, 144):
            a = run(binary, "stamped_clock", fps, 0.3, 0, 0, tmp)
            maximum = a["pair_spacing_steady"]["max_frames"]
            reference = {2: (0, 0, 0), 1: (800, 0, 0), 0: (1600, 960, 480)}
            print(f"{delay} ticks, {fps} fps: {maximum / 48:.3f} ms max steady error")
            if maximum != reference[delay][(30, 60, 144).index(fps)] or a["lost"] or a["duplicated"]:
                failures.append((delay, fps, maximum))
    if failures:
        raise SystemExit(f"Unexpected differences: {failures}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rom", type=Path, help="optional local header check")
    args = parser.parse_args()
    if args.rom:
        check_rom(args.rom)
    with tempfile.TemporaryDirectory() as work:
        compare(Path(work))
