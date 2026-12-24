"""Run the front end's checks in a folder of their own."""
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

with TemporaryDirectory() as folder:
    subprocess.run([Path(sys.argv[1]).resolve()], cwd=folder, check=True)
