"""Run a real fault only in a disposable child. No game or window needed."""
import os
import platform
import re
from pathlib import Path
import signal
import subprocess as sp
import sys
import tempfile


def main():
    with tempfile.TemporaryDirectory() as root:
        folder = Path(root) / "private-path"
        folder.mkdir()
        command = [sys.argv[1], str(folder) + os.sep]
        dest = folder / "diagnostics"
        with sp.Popen(command + ["hold"], stdin=sp.PIPE, stdout=sp.PIPE) as owner:
            try:
                assert owner.stdout.readline().strip() == b"ready"
                assert sp.run(command + ["stop"]).returncode == 2
            finally:
                owner.communicate(b"\n", timeout=10)
        sp.run(command + ["stop"], check=True)
        assert len(list(dest.glob("*.log"))) == 3
        report = (dest / "failure.txt").read_text()
        assert "hero 4\ntick 90" in report and "stage 4999" in report and "menu" not in report
        assert "failure simulation" in report
        failed = sp.run(command + ["crash"], timeout=15)
        if os.name == "nt":
            assert failed.returncode & 0xffffffff == 0xe0000042
            code = "e0000042"
        else:
            assert failed.returncode == -signal.SIGABRT
            code = f"{signal.SIGABRT:08x}"
        assert f"fault={code}" in (dest / "fault.pending").read_text()
        (dest / "private.sav").write_text("private-save")
        for _ in range(4):
            sp.run(command + ["export"], check=True)
        bundle = (dest / "diagnostics.txt").read_text()
        assert f"fault={code}" in bundle and "hero 6\ntick 91" in bundle and report in bundle
        assert "private" not in bundle and "password" not in bundle
        assert not (dest / "fault.pending").exists()
        assert all(p.stat().st_size <= 32768 for p in dest.glob("*.log"))
        assert sum(p.stat().st_size for p in dest.iterdir()) < 400 * 1024
        if sys.platform.startswith("linux") and platform.machine() == "x86_64":
            trapped = sp.run(command + ["trap"], timeout=15)
            assert trapped.returncode == -signal.SIGILL
            interrupted = (dest / "fault.pending").read_text()
            assert re.search(r"image_offset=[0-9a-f]{8}\n$", interrupted), interrupted[-90:]
            sp.run(command + ["export"], check=True)
            assert "fault=00000004" in (dest / "crash.txt").read_text()
        # Failure to write diagnostics must remain recoverable.
        with tempfile.NamedTemporaryFile() as bad:
            assert sp.run([command[0], bad.name + os.sep, "stop"]).returncode == 2


if __name__ == "__main__":
    main()
