"""Private Linux diagnostics check. Use disposable profiles and a real window.

    python3 absolute-zero/tests/sentinel.py BUILD MKMSZ.z64 CHARACTERS [APP]
"""
import os
from pathlib import Path
import resource
import signal
import subprocess as sp
import sys
import tempfile
import time


def main():
    build, rom, roster, *override = (Path(p).resolve() for p in sys.argv[1:])
    app = override[0] if override else build / "absolute-zero"
    script = Path(__file__).resolve().with_name("reproduce.py")
    # Disable any OS core for this deliberate fault. Only the sanitized
    # text emitted by the application should remain in this test.
    resource.setrlimit(resource.RLIMIT_CORE, (0, 0))
    with tempfile.TemporaryDirectory() as profile:
        env = dict(os.environ, HOME=profile, XDG_DATA_HOME=profile, APPIMAGE_EXTRACT_AND_RUN="1")
        root = Path(profile) / "AbsoluteZero"
        root.mkdir()
        folder = root / "diagnostics"
        bundle = folder / "diagnostics.txt"

        def run(*cmd, result=0):
            p = sp.run(cmd, cwd=root, env=env, text=True, capture_output=True, timeout=100)
            assert p.returncode == result, (p.returncode, p.stdout[-200:], p.stderr[-400:])
            return p.stdout + p.stderr

        test = [build / "sentinel_test", rom, roster / "jax"]
        check = [sys.executable, script, bundle, build / "probe", rom, "--roster", roster]
        run(*test, "error")
        incident = (folder / "failure.txt").read_text()
        for marker in ("mode=story", "fighter=jax", "phase=gameplay", "enemy slot=2",
                       "kind=2 equipment=armed", "action=503", "launch30=10000000",
                       "tick 0000000386", "step 386 PC ", "RA 80032458: address 9021b910"):
            assert marker in incident, marker
        # The lifted path can report the function entry instead of the
        # interpreter instruction. RA, bad address and step agree.
        assert "PC 80055364" in incident or "PC 80031784" in incident
        run(*test, "good")
        run(*test, "review")
        assert "840 inputs, 600 pre-step digests matched" in run(*check, "--incident", "standalone")
        # The deliberately corrupted descriptor is absent on a clean run.
        assert "difference at tick 386" in run(*check, result=2)
        for move in ("kicks", "extended"):
            run(*test, move)
            run(*test, "review")
        saved = list((root / "replays").glob("*.azclip"))
        assert len(saved) == 6 and all(Path(str(file) + ".preview").stat().st_size == 69124 for file in saved)
        print("Cold replay of three Jax strings and six overlapping writes passed.", flush=True)
        run(*test, "overflow")
        assert "truncated=1" in bundle.read_text()
        assert "needs earlier inputs" in run(*check, "--incident", "standalone", result=2)
        print("Controlled failure preserved. 840-step reproduction, divergence and prefix limit checked.", flush=True)

        # A new process is needed. The recording must survive both a real
        # signal mid-game and the next startup's rotation. Use a separate
        # process group since AppImage's extract-and-run has a parent.
        with sp.Popen([app, "--rom", rom, "--stage", "temple", "--checkpoint", "2", "--mute",
                       "--compact", "--fps", "60"], cwd=root, env=env, start_new_session=True) as p:
            try:
                deadline = time.monotonic() + 45
                while True:
                    log = folder / "session.log"
                    if log.exists() and "stage=0 tick=0" in log.read_text():
                        break
                    assert p.poll() is None and time.monotonic() < deadline, "did not reach Temple"
                    time.sleep(.05)
                time.sleep(1)
                os.killpg(p.pid, signal.SIGABRT)
                assert p.wait(timeout=10) != 0
            finally:
                if p.poll() is None:
                    p.kill()
        for _ in range(2):
            run(app, "--export-diagnostics")
        text = bundle.read_text()
        assert incident in text and "fault=00000006" in text
        assert "gpu=" in text and "mode=stock" in text
        assert all(s not in text for s in (profile, "private-token", str(rom), str(roster)))
        assert "pre-step digests matched" in run(*check, "--incident", "crash")
        print("Fatal signal, restart, export, privacy and stock campaign reproduction passed.")


if __name__ == "__main__":
    main()
