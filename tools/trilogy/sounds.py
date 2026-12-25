"""Which recordings each sound of the Trilogy plays, so that compare.py can tell one from another.

    sounds.py RANDOMIZER MKT WORK

writes WORK/sounds.json: {number of the sound: [numbers of its recordings]}. Packages know their
recordings by the same numbers (import.json).
"""

import json
import sys
from pathlib import Path


def main():
    reference, mkt, work = sys.argv[1:]
    sys.path[:0] = [str(Path(__file__).resolve().parents[2] / "absolute-zero/soul/fighters"), str(Path(reference) / "src"), reference]
    from mkmszr.fighter_import import sound

    import roster

    bank, out = sound.MktSoundBank(Path(mkt).read_bytes()), {}
    for event in range(0x400):
        try:
            out[event] = list(roster.Fighter.sound(bank, "x", event)[1].values())
        except Exception:
            continue  # music, or no sound
    (Path(work) / "sounds.json").write_text(json.dumps(out))
    print(len(out), "sounds")


if __name__ == "__main__":
    main()
