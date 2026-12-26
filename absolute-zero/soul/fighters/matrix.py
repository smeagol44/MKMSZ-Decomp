"""Write docs/soul-characters.md, the table of who is in and what he can do.

What he can do comes from the templates in this folder. What was seen in the running
game comes from the records of tests/roster_play.py in docs/campaigns/soul/soul5. A move or a combo
without a record is shown as not checked. Whether he does it as in the Trilogy comes from takes.tsv
there, which tools/trilogy/compare.py writes. A move that isn't the same in every take needs a line in
differences.json that says why.

    matrix.py            # writes it from the templates in this folder
    matrix.py --check    # fails if it's out of date
"""

import json
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
RECORDS = HERE.parents[2] / "docs" / "campaigns" / "soul" / "soul5"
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
    "cyrax": "The teleport and the air throw have commands without Run and directions. The air throw begins in the air, as everybody's.",
    "ermac": "",
    "jade": "",
    "jax": "Ground Pound has a command in place of a held button.",
    "johnny-cage": "",
    "kabal": "Ground Saw has a command without Run. The dash leaves the enemy spinning.",
    "kano": "Both Cannonballs have commands in place of held buttons.",
    "khameleon": "Has moves of Kitana and Mileena at the same time. In the Trilogy she changes between them. Her grey clothes stay grey with every outfit.",
    "kitana": "Square Wave Punch goes over the head of somebody who stands, as in the Trilogy.",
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
    "sonya": "Square Wave Punch goes over the head of somebody who stands, as in the Trilogy. Leg Grab throws the enemy without the pair of them drawn together.",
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
| Implemented, 4 | Special moves that he has here |
| Runs, 4 / 3 | Seen to start in the running game / seen to damage the first enemy. That alone doesn't say that a move is right |
| Behaves, 3 of 4 | Moves that go as in the original in every take that was compared: length, way, facing, blow, hitbox, damage, the enemy's way, projectiles and sounds, each within a small tolerance |
| Looks, 4 of 4 | Moves that show the same pictures at the same time in every take, his own and those of projectiles |
| Not compared | Moves without a recording of the original. Nobody knows how close they are |
| Combos, 3 / 3 | Strings / seen to hit with every press |

**What everybody has:** his own pictures for all states of the game's player, with up to
31 colors; his own walking pace and footsteps; punches, kicks, uppercut, sweep, roundhouse, jump attacks and a throw; his own combos
from the Trilogy; his voices and the sounds of his moves; an icon, a help text and a
command for each move; other colors for the clothes; and the powers of the game that unlock his moves one
by one, in the story and in the Randomizer.

**What nobody has:** fatalities and other finishers, Aggressor, Brutalities, and moves
of the running game. This game has no place for them. Damage follows this game's scale.

**How it was compared.** The original game ran in an emulator with the same commands. Every tick of its fighter,
enemy, projectiles, hitboxes and sounds was recorded, once with the enemy near, once far away and once on
guard. The same moves were recorded here and laid beside it
([how](campaigns/soul/soul5.md#how-a-move-is-compared), [every take](campaigns/soul/soul5/takes.tsv)). *Meant* marks a difference that this game asks for, *open* one that
isn't solved. Blows, movement and combos were compared the same way
([every take](campaigns/soul/soul5/ordinary.tsv), [what stays this game's](campaigns/soul/soul5.md#what-stays-this-games)). Smaller parts of effects, such as smoke and sparks of many pieces, are not compared at all.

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


def recorded(name):
    rows = [line.split("\t") for line in (RECORDS / name).read_text(encoding="utf-8").splitlines()[1:]]
    out = {}
    for row in rows:
        out.setdefault((row[0], row[1]), {})[row[2]] = row[-1]
    return out


def compared(takes, who, move):
    """What differs, for each take of a move that the original has too."""

    return [said for said in takes.get((who, move), {}).values() if said != "not recorded"]


def beside(found, why, name):
    """A move beside the original, in words."""

    close = sum(said == "nothing" for said in found)
    if not found and (not why or why[0] != "unverified"):
        sys.exit(f"{name} was not compared: differences.json has to say why")
    if found and close < len(found) and not why:
        sys.exit(f"{name} differs from the original: differences.json has to say why")
    if not found:
        return f"not compared. {why[1]}"
    marks = {"adapted": "Meant: ", "open": "Open: "}
    if not why or close == len(found) and why[0] != "adapted":
        return "the same in every take"
    return f"{close} of {len(found)} takes the same. {marks[why[0]]}{why[1][0].lower() + why[1][1:]}"


def page():
    names, moves, total, full, whole_roster = [], [], 0, 0, [0, 0, 0]
    takes, differ = recorded("takes.tsv"), read(HERE / "differences.json")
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
        same = [(all(t == "nothing" for t in found), not any("pictures" in t for t in found)) for found in (compared(takes, folder.name, m) for m in he["moves"]) if found]
        for sums, (b, p) in ((whole_roster, one) for one in same):
            sums[0], sums[1], sums[2] = sums[0] + b, sums[1] + p, sums[2] + 1
        names.append(f"| [{who['name']}](#{who['name'].lower().replace(' ', '-')}) | {'Partial' if missing else 'Full'} | {len(he['moves'])} | {starts} / {hits} | {sum(b for b, _ in same)} of {len(same)} | {sum(p for _, p in same)} of {len(same)} | {len(he['moves']) - len(same)} | {combos} / {whole} | {text} |")
        moves.append(f'\n<a id="{folder.name}"></a>\n\n### {who["name"]}\n\n| Move | Command | Unlocked by | In the running game | Beside the Trilogy |\n|---|---|---|---|---|\n')
        for name in he["moves"]:
            m = read(folder / "moves" / f"{name}.json")
            where = ", in the air" if m.get("only_in_air") else ", also in the air" if m.get("in_air") and not m.get("grab") else ""
            where = ", in the air" if "grab" in m else where
            said = " or ".join(command(c) for c in m["commands"])
            moves.append(f"| {m['title']} | {said}{where} | {POWERS[m['power']]} | {seen(played.get((folder.name, name)))} | {beside(compared(takes, folder.name, name), differ.pop(f"{folder.name}/{name}", None), f"{folder.name}/{name}")} |\n")
    body = [HEAD, "## Overview\n\n", "| Character | Special moves | Implemented | Runs | Behaves | Looks | Not compared | Combos | Notes |\n|---|---|---:|---:|---:|---:|---:|---:|---|\n"]
    body += [n + "\n" for n in names]
    body.append(f"\n{len(names)} characters, {total} special moves, {full} characters full. Of {whole_roster[2]} moves that were compared, {whole_roster[0]} behave as in the original in every take and {whole_roster[1]} show the same pictures.\n\n")
    if differ:
        sys.exit(f"differences.json has moves that nobody has: {', '.join(differ)}")
    body.append(TAIL)
    body.append("## Moves\n\nF, B, U and D are forward, back, up and down, one after the other. HP, LP, HK and LK are the punches and kicks.\n*In the running game* has the health that the first enemy of Temple lost. Moves without damage are ice, nets, teleports, shields, invisibility, flight and lifts.\n")
    return "".join(body + moves)


def leaves(options):
    return sum(leaves(o["then"]) if o.get("then") else 1 for o in options)


TAIL = """**Not in:** Motaro and Shao Kahn. Their pictures are packed in another way than those of the
fighters, and neither has the poses that a player of this game needs, such as ducking
or being thrown. The two hidden entries 28 and 29 of the Trilogy's list repeat others.

**Checked for each of them** in the running game: every special move with an enemy, every combo until its last
hit, the places of the game (rope, ledge, post, pickup), and eight stages with random input. The
[report](campaigns/soul/soul5.md) has the numbers, and the records are [moves.tsv](campaigns/soul/soul5/moves.tsv),
[combos.tsv](campaigns/soul/soul5/combos.tsv) and [takes.tsv](campaigns/soul/soul5/takes.tsv). Nobody has played whole campaigns
with all of them yet, and balance is a first guess.

"""

if __name__ == "__main__":
    text = page()
    if sys.argv[1:] == ["--check"]:
        if OUT.read_text(encoding="utf-8") != text:
            sys.exit(f"{OUT.name} is out of date: run matrix.py")
    else:
        OUT.write_text(text, encoding="utf-8")
