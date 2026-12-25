"""Write docs/soul-characters.md, the table of who is in and what he can do.

What he can do comes from the templates in this folder. What was seen in the running
game comes from the records of tests/roster_play.py in docs/campaigns/soul/soul2. A move or a combo
without a record is shown as not checked.

    matrix.py            # writes it from the templates in this folder
    matrix.py --check    # fails if it's out of date
"""

import json
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
RECORDS = HERE.parents[2] / "docs" / "campaigns" / "soul" / "soul2"
OUT = HERE.parents[2] / "docs" / "soul-characters.md"
WAYS = {"forward": "F", "back": "B", "up": "U", "down": "D"}
BUTTONS = {"high-punch": "HP", "low-punch": "LP", "high-kick": "HK", "low-kick": "LK", "block": "Block", "run": "Run"}
POWERS = {
    "ice-blast": "Ice Blast", "directional-ice": "Directional Ice", "air-ice-blast": "Air Ice Blast", "ice-clone": "Ice Clone",
    "ice-shatter": "Ice Shatter", "super-slide": "Super Slide", "freeze-on-contact": "Freeze on Contact", "polar-blast": "Polar Blast",
}
# What isn't in, or is done in another way than in the Trilogy. "-" before a missing move.
NOTES = {
    "baraka": "Blade Spin has a command of its own, since Run is taken.",
    "classic-sub-zero": "His slide is the game's own.",
    "cyber-smoke": "",
    "cyrax": "The teleport and the air throw have commands without Run and directions.",
    "ermac": "",
    "jade": "",
    "jax": "Ground Pound has a command in place of a held button.",
    "johnny-cage": "",
    "kabal": "Ground Saw has a command without Run. The dash leaves the enemy spinning.",
    "kano": "Both Cannonballs have commands in place of held buttons.",
    "khameleon": "Has moves of Kitana and Mileena at the same time. In the Trilogy she changes between them. Her grey clothes stay grey with every outfit.",
    "kitana": "",
    "kung-lao": "The spin has a command in place of repeated Run.",
    "liu-kang": "Bicycle Kick has a command in place of a held button.",
    "mileena": "",
    "nightwolf": "Spirit Shield keeps everything off him. It doesn't send projectiles back.",
    "noob-saibot": "The cloud holds an enemy. Disabled buttons would mean nothing to this game's enemies. He stays black with every outfit.",
    "rain": "The orb carries an enemy up and drops him. It isn't steered.",
    "rayden": "",
    "reptile": "",
    "scorpion": "",
    "sektor": "",
    "shang-tsung": "-morphs into others. One character is loaded at a time. The eruption comes out where the enemy stands.",
    "sheeva": "",
    "sindel": "Flight ends by itself or with a second press.",
    "smoke": "His clothes are grey, so the outfit setting doesn't show.",
    "sonya": "Leg Grab throws the enemy without the pair of them drawn together.",
    "stryker": "Baton Toss throws the enemy without the pair of them drawn together.",
}
HEAD = """# Characters from the Trilogy

Everybody that [SOUL](soul.md) takes out of an owner's Mortal Kombat Trilogy image
(N64, USA, Rev. 2). One import installs all of them. This page is written by
[matrix.py](../absolute-zero/soul/fighters/matrix.py) from the definitions, so the
moves and commands are the ones that the game uses.

**What the marks mean**

| Mark | Meaning |
|---|---|
| Full | All of his special moves are in, as in the Trilogy's list of moves. Differences are in the notes. |
| Partial | He is complete to play, but the named move is missing |
| Loads | `soul extract` and `soul check` accept him. That alone says nothing about his moves |
| Moves, 4 / 4 / 3 | Defined / seen to start in the running game / seen to damage the first enemy |
| Combos, 3 / 3 | Strings / seen to hit with every press |

**What everybody has:** his own pictures for all states of the game's player, with up to
31 colors; punches, kicks, uppercut, sweep, roundhouse, jump attacks and a throw; his own combos
from the Trilogy; his voices and the sounds of his moves; an icon, a help text and a
command for each move; other colors for the clothes; and the powers of the game that unlock his moves one
by one, in the story and in the Randomizer.

**What nobody has:** fatalities and other finishers, Aggressor, Brutalities, and moves
of the running game. This game has no place for them. Damage follows this game's scale.

"""


def command(c):
    keys = c.get("press", c.get("release", []))
    keys = keys if isinstance(keys, list) else [keys]
    text = ", ".join(WAYS[w] for w in c.get("sequence", []))
    if keys:
        text += (" + " if text else "") + "+".join(BUTTONS[k] for k in keys)
    if "hold" in c:
        text += f" while {BUTTONS[c['hold']]} is held"
    return ("hold and release " if "release" in c else "") + text


def read(path):
    return json.loads(path.read_text(encoding="utf-8"))


def record(name):
    rows = [line.split("\t") for line in (RECORDS / name).read_text(encoding="utf-8").splitlines()[1:]]
    return {(who, what): (first, damage) for who, what, first, damage in rows}


def seen(row):
    """A move in the running game."""
    if not row or row[0] != "started":
        return "not checked" if not row else "doesn't start"
    return "starts, does no damage" if row[1] == "-" else f"hits, {row[1]}"


def page():
    names, moves, total, full = [], [], 0, 0
    played, strings = record("moves.tsv"), record("combos.tsv")
    for folder in sorted(p.parent for p in HERE.glob("*/character.json")):
        who, he = read(folder / "soul.json"), read(folder / "character.json")
        note = NOTES[folder.name]
        missing, _, rest = note[1:].partition(".") if note.startswith("-") else ("", "", note)
        full += not missing
        total += len(he["moves"])
        combos = sum(leaves(t) for t in he.get("combos", {}).values() if isinstance(t, list))
        text = " ".join(filter(None, [f"Missing: {missing.strip()}." if missing else "", rest.strip()]))
        rows = [played.get((folder.name, m)) for m in he["moves"]]
        starts, hits = (sum(seen(r).startswith(mark) for r in rows) for mark in (("starts", "hits"), "hits"))
        whole = sum(len(set(hit.split(" of "))) == 1 for (i, _), (hit, _) in strings.items() if i == folder.name)
        names.append(f"| [{who['name']}](#{folder.name}) | {'Partial' if missing else 'Full'} | yes | {len(he['moves'])} / {starts} / {hits} | {combos} / {whole} | {text} |")
        moves.append(f'\n<a id="{folder.name}"></a>\n\n### {who["name"]}\n\n| Move | Command | Unlocked by | In the running game |\n|---|---|---|---|\n')
        for name in he["moves"]:
            m = read(folder / "moves" / f"{name}.json")
            where = ", in the air" if m.get("only_in_air") else ", also in the air" if m.get("in_air") and not m.get("grab") else ""
            where = ", in the air" if "grab" in m else where
            said = " or ".join(command(c) for c in m["commands"])
            moves.append(f"| {m['title']} | {said}{where} | {POWERS[m['power']]} | {seen(played.get((folder.name, name)))} |\n")
    body = [HEAD, "## Overview\n\n", "| Character | Special moves | Loads | Moves | Combos | Notes |\n|---|---|---|---:|---:|---|\n"]
    body += [n + "\n" for n in names]
    body.append(f"\n{len(names)} characters, {total} special moves, {full} characters full.\n\n")
    body.append(TAIL)
    body.append("## Moves\n\nF, B, U and D are forward, back, up and down, one after the other. HP, LP, HK and LK are the punches and kicks.\nThe last column has the health that the first enemy of Temple lost. Moves without damage are ice, nets, teleports, shields, invisibility, flight and lifts.\n")
    return "".join(body + moves)


def leaves(options):
    return sum(leaves(o["then"]) if o.get("then") else 1 for o in options)


TAIL = """**Not in:** Motaro and Shao Kahn. Their pictures are packed in another way than those of the
fighters, and neither has the poses that a player of this game needs, such as ducking
or being thrown. The two hidden entries 28 and 29 of the Trilogy's list repeat others.

**Checked for each of them** in the running game: every state, every normal attack, the throw,
falls and death by eye, every special move with an enemy, every combo until its last
hit, and eight stages with random input. The [report](campaigns/soul/soul2.md) has the
numbers, and the records are [moves.tsv](campaigns/soul/soul2/moves.tsv) and [combos.tsv](campaigns/soul/soul2/combos.tsv). Nobody has played whole campaigns with all of them yet, and balance is a first guess.

"""

if __name__ == "__main__":
    text = page()
    if sys.argv[1:] == ["--check"]:
        if OUT.read_text(encoding="utf-8") != text:
            sys.exit(f"{OUT.name} is out of date: run matrix.py")
    else:
        OUT.write_text(text, encoding="utf-8")
