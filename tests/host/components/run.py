"""Compile and execute the Delta and audio component contracts on an x64 host."""
import argparse
from pathlib import Path
import subprocess
import sys
import tempfile
import struct

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "tools"))
import delta6
import delta7

# Unmodified production units exercised by the audio fixture. Read by
# tools/native_readiness.py for the behavior-verified level.
AUDIO_UNITS = ("src/n64/resident/audio/wess/wess_tick_service.c",
               "src/n64/resident/audio/wess/wess_enable_playback.c",
               "src/n64/resident/audio/wess/wess_in_event_range.c",
               "src/n64/resident/audio/audio_delay_samples.c")


def audio(bits, mutant=""):
    def f32(x):
        return struct.unpack("f", struct.pack("f", x))[0]

    lines = [f"pointer_bits {bits}"]
    for i in range(1, 513):
        elapsed, frac = divmod(65534 + i * (546133 + (mutant == "round")), 65536)
        order = (21 if mutant == "order" else 12) if 33 <= i < 480 else 0
        lines.append(f"tick {(i-2) % 2**32} {(elapsed-13) % 2**32} {frac} {order} 0")
    for count in range(32):
        for event in range(-1, 33):
            lines.append(f"range {int(0 <= event < count + (mutant == 'inclusive'))}")
    for rate in (8000, 22050, 44100, 48000):
        for ms in range(-10, 201):
            samples = int(f32(ms * f32(rate / 1000)))
            lines.append(f"delay {samples if mutant == 'unaligned' else samples // 8 * 8}")
    return lines


def run(cc, tmp):
    windows = Path(cc).stem == "clang-cl"
    flags = (["/nologo", "/std:c11", "/O2", "/fp:precise", "/clang:-ffp-contract=off",
              "/clang:-msse2"] if windows else
             ["-std=c11", "-O2", "-msse2", "-ffp-contract=off", "-fno-math-errno"])
    print(cc, *flags, flush=True)
    probes = {**delta6.FIXTURE_SET, **delta7.FIXTURE_SET,
              "audio": (["tests/host/components/audio.c", *AUDIO_UNITS], audio)}
    for name, (sources, oracle, *_) in probes.items():
        exe = tmp / (name + ".exe")
        include = ["-I" + str(ROOT / path) for path in ("experiments/delta6", "src/n64/include")]
        paths = [str(ROOT / path) for path in sources]
        if name == "production_selection":
            # Preserve the target rejection first. Only the second compilation
            # gives this leaf unit an opaque header in an isolated search path.
            syntax = "/Zs" if windows else "-fsyntax-only"
            result = subprocess.run([cc, *flags, *include, syntax, paths[-1]], cwd=tmp,
                                    capture_output=True, text=True)
            if not result.returncode or "check_actor" not in result.stdout + result.stderr:
                raise RuntimeError("expected target size rejection: " + result.stderr)
            include.insert(0, "-I" + str(ROOT / "tests/host/components/opaque"))
            print("selection: target rejected, checking opaque-header variant only")
        output = ["/Fe:" + str(exe)] if windows else ["-o", str(exe), "-lm"]
        subprocess.run([cc, *flags, *include, *paths, *output], cwd=tmp, check=True)
        lines = subprocess.check_output([exe], text=True, timeout=90).splitlines()
        if lines[0] != "pointer_bits 64":
            raise RuntimeError("x64 fixture required")
        result = delta6.compare(oracle(64), lines)
        if result["mismatched"]:
            raise RuntimeError(f"{name}: {result}")
        if name == "audio":
            for mutant in ("round", "order", "inclusive", "unaligned"):
                if not delta6.compare(audio(64, mutant), lines)["mismatched"]:
                    raise RuntimeError(f"survived: {mutant}")
        print(name, result["compared"], "lines passed", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("compiler", help="gcc, clang or clang-cl in an x64 developer shell")
    with tempfile.TemporaryDirectory() as directory:
        run(parser.parse_args().compiler, Path(directory))
