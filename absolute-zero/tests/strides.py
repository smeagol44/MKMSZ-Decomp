"""Private check of movement and control sounds with the takes driver and an installed roster."""
import os
from pathlib import Path
import re
import subprocess
import sys

takes, game, folder = [Path(arg).resolve() for arg in sys.argv[1:]]
script = """run 300 open 3:0,34:2004
walk 300 open 3:0,34:2000
punch 50 open 3:0,2:10,30:0
jump 300 open 3:0,3:1000,60:0
"""
tested = 0
for fighter in ["-", *sorted(path for path in folder.iterdir() if (path / "character.json").exists())]:
    result = subprocess.run([takes, game, fighter], input=script, text=True, capture_output=True,
                            env=dict(os.environ, BYWARD_THREADS="off"), check=True)
    moves = dict(re.findall(r"take (\w+)\n(.*?)(?=take |\Z)", result.stdout, re.S))
    assert " 30e " in moves["run"] and " 305 " in moves["walk"], fighter
    for action in ("walk", "run"):
        assert " sound " not in moves[action], (fighter, action, re.findall(r"sound (\S+)", moves[action]))
    assert " sound " in moves["punch"] and " sound 32" in moves["jump"], fighter
    tested += 1
print(f"Quiet walks and runs, audible punches and landings for {tested} fighters.")
