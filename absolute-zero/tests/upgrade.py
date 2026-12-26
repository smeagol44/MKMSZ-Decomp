#!/usr/bin/env python3
"""Private: importing the Trilogy again into a folder that somebody already uses.

  upgrade.py OLD/soul NEW/soul PROBE MKMSZ.z64 MKT.z64

OLD/soul is the tool of an earlier version, such as SOUL I's with four fighters
(main at 89e1377), SOUL II's (f86fa00), SOUL III's (c89414d) or SOUL IV's (2901b2c). With it this makes a player's folder: its fighters, one of them
edited, a character of the player's own, and another own one that has the name
of a fighter of the new version, as a .soul file. Then the new version imports twice.

Whatever the player changed or made has to stay as it is. Since SOUL III it can be told which files
of a fighter he changed: the rest of that fighter becomes new, and the old package is kept as well.
A change that doesn't fit the new version leaves the whole fighter alone. The untouched fighters have to become
what a fresh import makes, nobody may be there twice, the second import may change nothing, and a new fighter has to play with the Trilogy image out of reach.
"""
import hashlib
import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

EDITED, BROKEN, OWN, SAME_NAME, NEW = "rayden", "reptile", "my-own", "scorpion", "kabal"


def run(*command):
    done = subprocess.run([str(c) for c in command], capture_output=True, text=True, timeout=300)
    if done.returncode:
        sys.exit(f"{' '.join(map(str, command))}\n{done.stdout}{done.stderr}")
    return done.stdout


def files(folder):
    return {str(p.relative_to(folder)): hashlib.sha256(p.read_bytes()).hexdigest() for p in sorted(folder.rglob("*")) if p.is_file()}


def people(folder):
    return sorted(p.stem if p.suffix == ".soul" else p.name for p in folder.iterdir())


def check(good, text):
    print("ok  " if good else "BAD ", text)
    return good


def main():
    if len(sys.argv) != 6:
        sys.exit(__doc__)
    old, new, probe, image, donor = (Path(a).resolve() for a in sys.argv[1:])
    good = True
    with tempfile.TemporaryDirectory() as scratch:
        folder, aside = Path(scratch) / "characters", Path(scratch) / "aside"
        folder.mkdir()
        run(old, "extract", donor, folder)
        shutil.rmtree(folder / SAME_NAME, ignore_errors=True)
        first = people(folder)
        move = next(p for p in sorted((folder / EDITED / "moves").glob("*.json")) if '"damage"' in p.read_text())
        text = json.loads(move.read_text())
        move.write_text(json.dumps(text | {"title": "My Own Bolt"}, indent=2))
        other = next(p for p in sorted((folder / BROKEN / "moves").glob("*.json")) if '"damage"' in p.read_text())
        other.write_text(other.read_text().replace('"do": "', '"do": "no-', 1))
        run(old, "new", folder, OWN, "Mine")
        run(old, "new", aside, SAME_NAME, "Not That One")
        run(old, "pack", aside / SAME_NAME, folder / f"{SAME_NAME}.soul")
        before = files(folder)

        said = run(new, "import", donor, folder).strip()
        after, there = files(folder), people(folder)
        merges = "0 updated with your changes" not in said
        theirs = {k: v for k, v in before.items() if k.startswith((*([] if merges else [f"{EDITED}/"]), f"{BROKEN}/", f"{OWN}/", f"{SAME_NAME}.soul"))}
        good &= check(all(after.get(k) == v for k, v in theirs.items()), f"{len(theirs)} files of edited, own and packed characters are as they were")
        fresh = Path(scratch) / "fresh"
        fresh.mkdir()
        run(new, "extract", donor, fresh)
        good &= check(all(files(folder / who) == files(fresh / who) for who in first if who not in (EDITED, BROKEN)), f"the other {len(first) - 2} old ones are as a fresh import makes them")
        if merges:
            mine, new_ones = files(folder / EDITED), files(fresh / EDITED)
            other = {k for k in {*mine, *new_ones} if mine.get(k) != new_ones.get(k)} - {f"moves/{move.name}"}
            # What his move names and the new version has no more comes along.
            entries = lambda where, k: json.loads((where / EDITED / k).read_text()) if (where / EDITED / k).exists() else {}
            whole = all(k not in new_ones or k.endswith(".json") and all(entries(folder, k).get(n) == v for n, v in entries(fresh, k).items()) for k in other if "/" not in k)
            good &= check(whole and all("/" not in k or k not in new_ones for k in other), f"of {EDITED} all is new but his move" + (f", which still needs entries in {', '.join(sorted(other))}" if other else ""))
            good &= check(files(Path(f"{folder}-kept") / EDITED) == {k.split("/", 1)[1]: v for k, v in before.items() if k.startswith(f"{EDITED}/")}, f"the old {EDITED} is kept whole")
        good &= check(len(there) == len(set(there)), f"{said}, {len(there)} in all, nobody twice")
        good &= check(set(first) | {OWN, SAME_NAME, NEW} <= set(there), "old, own and new ones are there")
        good &= check(run(new, "import", donor, folder).startswith("0 new, 0 updated") and files(folder) == after, "a second import adds and changes nothing")
        good &= check("My Own Bolt" in move.read_text(), f"{EDITED} still has his edited move")
        run(new, "check", *sorted(p for p in folder.iterdir() if p.name != BROKEN))
        good &= check(True, f"all of them but {BROKEN}, whom the player broke, load")
        for who in (NEW, EDITED, OWN, f"{SAME_NAME}.soul"):
            text = run(probe, image, "--stage", 0, "--seed", "abc", "--options", "powers", "--character", folder / who, "--run", "300:0,60:2000,3:10")
            good &= check("unproven 0 missing 0" in text, f"{who} plays, without the Trilogy image")
    return not good


if __name__ == "__main__":
    sys.exit(main())
