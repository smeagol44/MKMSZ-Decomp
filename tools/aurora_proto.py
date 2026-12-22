"""Build and run the Aurora shell prototypes in experiments/delta7/shell.

Each prototype is optional. A missing compiler or library is recorded as
unavailable, never as a pass. Every prototype must reproduce the headless
core's simulation digest; presentation digests may differ by rate and are
reported only. No game code, ROM or media is involved.

  core      shell_core.c + shell_headless.c with gcc, clang, and MinGW-w64 (link only)
  sdl2      the same script through SDL2's event queue (pkg-config sdl2)
  imgui     a headless Dear ImGui overlay reading a const snapshot (imgui.h, libimgui)
"""

import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SHELL = ROOT / "experiments/delta7/shell"
OUT = ROOT / "build/aurora-proto.json"
CORE = [str(SHELL / "shell_core.c")]
STRICT = ["-std=c11", "-O2", "-Wall", "-Wextra", "-Werror"]


def run(cmd, env=None, timeout=120):
    try:
        p = subprocess.run(cmd, capture_output=True, text=True, timeout=timeout, env=env)
        return p.returncode, p.stdout, p.stderr
    except (OSError, subprocess.TimeoutExpired) as exc:
        return None, "", type(exc).__name__


def parse(lines, prefix):
    rows = {}
    for line in lines.splitlines():
        parts = line.split()
        if parts and parts[0] == prefix and parts[1].isdigit():
            rows[int(parts[1])] = dict(zip(parts[2::2], parts[3::2]))
    return rows


def core(tmp):
    res = {"status": "unavailable", "builds": {}}
    digests = {}
    for cc in ("gcc", "clang"):
        if not shutil.which(cc):
            res["builds"][cc] = "not found"
            continue
        exe = tmp / f"headless-{cc}"
        code, _, err = run([cc, *STRICT, *CORE, str(SHELL / "shell_headless.c"), "-o", str(exe)])
        if code != 0:
            res["builds"][cc] = "build failed: " + err.strip()[:200]
            continue
        code, out, _ = run([str(exe)])
        rows = parse(out, "headless")
        res["builds"][cc] = rows
        digests[cc] = {r["digest"] for r in rows.values()}
    mingw = "x86_64-w64-mingw32-gcc"
    if shutil.which(mingw):
        code, _, err = run([mingw, *STRICT, *CORE, str(SHELL / "shell_headless.c"), "-o", str(tmp / "headless.exe")])
        res["builds"]["mingw-w64"] = "linked (not executed)" if code == 0 else "build failed: " + err.strip()[:200]
    if digests:
        all_d = set().union(*digests.values())
        res["digest"] = sorted(all_d)
        res["status"] = "passed" if len(all_d) == 1 else "failed"
        if res["status"] == "failed":
            res["reason"] = "simulation digest depends on rate or compiler"
    return res


def headless_digest(report):
    return report["core"].get("digest", [None])[0]


def sdl2(tmp, want):
    if not shutil.which("pkg-config") or run(["pkg-config", "--exists", "sdl2"])[0] != 0:
        return {"status": "unavailable", "reason": "SDL2 development files not found (pkg-config sdl2)"}
    flags = run(["pkg-config", "--cflags", "--libs", "sdl2"])[1].split()
    exe = tmp / "shell-sdl"
    code, _, err = run(["gcc", "-std=c11", "-O2", "-Wall", "-Wextra", *CORE, str(SHELL / "shell_sdl.c"), *flags,
                        "-o", str(exe)])
    if code != 0:
        return {"status": "failed", "reason": "build: " + err.strip()[:200]}
    env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
    code, out, err = run([str(exe)], env=env)
    if code != 0:
        return {"status": "failed", "reason": f"run status {code}: " + err.strip()[:200]}
    info = {}
    for line in out.splitlines():
        p = line.split()
        if p[0] == "sdl" and not p[1].isdigit():
            info[p[1]] = p[2]
    rows = parse(out, "sdl")
    ok = all(r["user"] == want for r in rows.values())
    return {"status": "passed" if ok else "failed", "info": info, "rates": rows,
            "reason": None if ok else "nanosecond user events did not reproduce the headless digest",
            "note": "the key path uses millisecond timestamps; its digest is expected to differ when an input "
                    "lies within 1 ms of a tick boundary"}


def imgui(tmp, want):
    inc = Path("/usr/include/imgui")
    if not (inc / "imgui.h").exists() or not shutil.which("g++"):
        return {"status": "unavailable", "reason": "Dear ImGui headers or g++ not found"}
    obj = tmp / "core.o"
    code, _, err = run(["gcc", "-std=c11", "-O2", "-c", *CORE, "-o", str(obj)])
    exe = tmp / "shell-imgui"
    code, _, err = run(["g++", "-std=c++17", "-O2", "-Wall", "-Wextra", f"-I{inc}", f"-I{SHELL}",
                        str(SHELL / "shell_imgui.cpp"), str(obj), "-limgui", "-lstb", "-o", str(exe)])
    if code != 0:
        return {"status": "unavailable", "reason": "link: " + (err.strip().splitlines() or [""])[-1][:200]}
    code, out, err = run([str(exe)])
    if code != 0:
        return {"status": "failed", "reason": f"run status {code}"}
    rows = parse(out, "imgui")
    ok = all(r["digest_off"] == want and r["digest_on"] == want for r in rows.values())
    version = next((line.split()[2] for line in out.splitlines() if line.startswith("imgui version")), None)
    return {"status": "passed" if ok else "failed", "version": version, "rates": rows,
            "reason": None if ok else "the overlay changed the simulation digest",
            "note": "mean_build_us is host timing, informative only"}


def run_all():
    with tempfile.TemporaryDirectory() as td:
        tmp = Path(td)
        report = {"core": core(tmp)}
        want = headless_digest(report)
        if want is None:
            report["sdl2"] = report["imgui"] = {"status": "unavailable", "reason": "no headless reference"}
        else:
            report["sdl2"] = sdl2(tmp, want)
            report["imgui"] = imgui(tmp, want)
    return report


def main():
    report = run_all()
    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text(json.dumps(report, indent=1) + "\n")
    for k, v in report.items():
        print(f"{k}: {v['status']}" + (f" ({v['reason']})" if v.get("reason") else ""))
    print(OUT)
    return 1 if any(v["status"] == "failed" for v in report.values()) else 0


if __name__ == "__main__":
    sys.exit(main())
