"""Compile file boundaries and Sigma V/VI input runs. No cartridge data."""
import csv
import sys
from pathlib import Path

root = Path(sys.argv[1])
files = list(csv.DictReader((root / "config/files.tsv").read_text().splitlines(), delimiter="\t"))
tape = root / "docs/campaigns/sigma/sigma5/temple-tape.tsv"
with open("index.inc", "w", encoding="ascii") as out:
    print("static const File files[] = {", file=out)
    for row in files:
        print("    {0x%(id)s, 0x%(start)s, 0x%(end)s, %(flag)s}," % row, file=out)
    print("};\nstatic const Run tape[] = {", file=out)
    step = 0
    folder = tape.parent.parent / "sigma6"
    for path in [tape, *(folder / f"{stage}-tape.tsv" for stage in ("wind", "earth", "water", "fire", "prison"))]:
        for run in csv.DictReader(path.read_text().splitlines(), delimiter="\t"):
            step += int(run["steps"])
            print("    {%d, 0x%s}," % (step, run["pad"]), file=out)
    print("};", file=out)
    assert step == 37376
