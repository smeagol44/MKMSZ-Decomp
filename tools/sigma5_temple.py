"""Decode and check the Temple stage: scene links, gates, columns, triggers and enemy commands.

Everything printed here is read from the authenticated ROM. The checks tie
the overlay's tables to the scene files they select from, so a wrong reading
of either side fails.

    python3 tools/sigma5_temple.py ROM [--markdown]
"""
import argparse
from collections import defaultdict
import struct

from layout import read_rom, require, rows
from prism_world import STOP, STREAMS, commands, playback, scene_objects, tables
from sigma3_fire import index, table
from traces.audio.trace_geometry_sound import payload

BASE, TEXT_END, FILE_END, END = 0x802ECE30, 0x802F1850, 0x802F1A80, 0x802F1AE0
GATES, PICKUPS, AWARD = 0x802F1A5C, 0x802F188C, 0x802F1814
COLUMNS = {0x137 + i: 0x16 + i for i in range(4)}
ROUTES = ((0x800, "Hides the backdrop layer (8009FBF0)"), (0x30, "Fall"), (0x200, "Follow a floor height"),
          (0x100, "Left view limit"), (0x400, "Right view limit"), (0x1000, "Hold the view at X"),
          (0x2000, "Center the view offset"))
CODE = {0: "Map mechanism, needs flag 0x80", 1: "Exit jump at the top", 12: "Unused by the overlay's code",
        13: "Bar above the pit", 6: "Rope shaft, also shows the exit actor"}


class Temple:
    def __init__(self, rom):
        self.data = payload(rom, "A0")
        require(BASE + len(self.data) == FILE_END, "Temple file end")
        parts = tables(payload(rom, "65"), ">")
        self.scene = {name: [struct.unpack(f">{len(r) // 4}i", r) for r in parts[name]] for name in parts}
        objects = payload(rom, "61")
        self.objects = [o[9:] for o in scene_objects(objects, ">")]
        self.steps = {i: len(s) for i, s in playback(objects, ">").items()}
        start = STREAMS["TEMPLE"][0] - 0x80000400 + 0x1000
        self.commands = commands(rom, ">", start)

    def word(self, address):
        return struct.unpack_from(">I", self.data, address - BASE)[0]

    def references(self):
        """Direct lui-based addresses formed by this overlay's code, per function start."""
        starts = sorted(int(r["start"], 16) for r in rows("config/functions.tsv") if r["scope"] == "overlay_temple")
        found, upper = defaultdict(set), {}
        for pc in range(BASE, TEXT_END, 4):
            word = self.word(pc)
            opcode, rs, rt = word >> 26, word >> 21 & 31, word >> 16 & 31
            low = (word & 0xFFFF) - ((word & 0x8000) << 1)
            if pc in starts:
                upper = {}
            if opcode == 0x0F:
                upper[rt] = (word & 0xFFFF) << 16
            elif rs in upper and (opcode == 9 or 0x20 <= opcode < 0x30):
                found[(upper[rs] + low) & 0xFFFFFFFF].add(max(s for s in starts if s <= pc))
        return found


def analyze(rom):
    t = Temple(rom)
    blocks, floors, triggers = (t.scene[k] for k in ("blocks", "floors", "triggers"))
    out = {"counts": {k: len(v) for k, v in t.scene.items() if v}, "objects": len(t.objects), "steps": t.steps}
    require(out["counts"] == dict(blocks=26, floors=10, ropes=1, triggers=33, placements=47), out["counts"])
    out["gates"] = []
    for i in range(4):
        gate, source, wall = struct.unpack_from(">3h", t.data, GATES + 6 * i - BASE)
        (x, y, _), (sx, sy, _) = t.objects[gate], blocks[wall][:3]
        require(t.steps[source] == 16 and abs(x - sx) <= 11 and abs(y - sy) <= 90, ("gate", i))
        out["gates"].append((i, x, y, gate, source, wall))
    out["columns"] = []
    for i, (model, block) in enumerate(COLUMNS.items()):
        (x, y, _), (bx, by, _, width, height) = t.objects[model], blocks[block][:5]
        require(abs(x - bx) <= 2 and abs(y - by) <= 3 and block in range(22, 26), ("column", i))
        out["columns"].append((i + 1, x, y, model, block, width, height))
    out["triggers"] = []
    for i, r in enumerate(triggers):
        flags = r[6] & 0xFFFFFFFF
        effect = next((label for bit, label in ROUTES if flags & bit), "None in the scan")
        if i in CODE:
            effect = CODE[i] + ("" if effect.startswith("None") else ". " + effect)
        if flags & 0x200:
            effect += f" ({r[7]}, Y {floors[r[7]][1]})"
        out["triggers"].append((i, *r[:2], r[3], r[4], "on" if r[5] else "off", f"{flags:X}", effect))
    out["enemies"], slot, delay, alive, health = [], -1, 0, None, None
    for c in t.commands:
        if c[0] == 4:
            delay = c[1]
        elif c[0] == 3:
            alive = c[1]
        elif c[0] in (0, 1, 6):
            slot += 1
            mask = c[1] if c[0] == 6 else 0
            x, y, _, kind, amount, mode = c[1 + (c[0] == 6):]
            out["enemies"].append((slot, f"{mask:X}" if mask else "none", -x, -y, kind, amount, mode, delay))
    require(alive == 1 and len(out["enemies"]) == 9, "enemy commands")
    out["pickups"] = []
    for i in range(7):
        r = struct.unpack_from(">12i", t.data, PICKUPS + 48 * i - BASE)
        award = r[6] & 0xFFFFFFFF
        require(award == (0x800389BC if i < 4 else AWARD), "pickup award")
        out["pickups"].append((i, "Herbs" if i < 4 else f"Item {36 + r[5]}, difficulty 0 only", r[0] >> 8, r[1] >> 8, r[4]))
    refs = t.references()
    out["bss"] = {a: sorted(s) for a, s in sorted(refs.items()) if FILE_END <= a < END}
    out["floors"], out["rope"] = [(i, r[0], r[1]) for i, r in enumerate(floors)], t.scene["ropes"][0][:2]
    require(STOP == 0xFFFF, "stream stop")
    return out


def markdown(o):
    names = {int(r["start"], 16): r["name"] for r in rows("config/functions.tsv") if r["scope"] == "overlay_temple"}
    joined = lambda values: ", ".join(map(str, values)) or "none"  # noqa: E731
    return "\n".join([
        "# Temple stage catalog", "",
        "Generated by `python3 tools/sigma5_temple.py ROM --markdown`. Positions are world units.",
        "Y grows downward. Findings and evidence are in [Sigma V](sigma5.md).", "", "## Functions", "",
        table(("Start", "Name", "Unit", "Bytes", "Review", "Contract"), index("overlay_temple")), "",
        "## Scene files 61 and 65", "",
        joined(f"{v} {k}" for k, v in o["counts"].items()) + f" and {o['objects']} model objects. The rope starts at "
        f"{o['rope'][0]}, {o['rope'][1]}. Objects {joined(o['steps'])} hold {joined(sorted(set(o['steps'].values())))} "
        "recorded steps each, and the gates copy them.", "", "## Gates", "",
        table(("Gate", "X", "Y", "Object", "Source of its steps", "Wall block"), o["gates"]), "",
        "## Crushing columns", "",
        table(("Column", "X", "Y when down", "Object", "Wall block", "Width", "Height"), o["columns"]), "",
        "Each rests 324 units above that Y.", "", "## Triggers", "",
        "The box spans half the width to each side of X and the height above Y.", "",
        table(("Trigger", "X", "Y", "Width", "Height", "At load", "Flags", "Effect"), o["triggers"]), "",
        "## Floors", "", table(("Floor", "X", "Y"), o["floors"]), "",
        "## Enemy slots", "",
        "From the command stream at 800B2D40, positions converted to world signs. At most one fighter of a slot is alive.", "",
        table(("Slot", "Gate mask", "X", "Y", "Kind", "Fighters", "Mode", "Delay"), o["enemies"]), "",
        "## Pickups", "", table(("Record", "Award", "X", "Y", "Kind"), o["pickups"]), "",
        "## Overlay state 802F1A80 to 802F1ADF", "",
        table(("Address", "Functions with a direct reference"),
              [(f"{a:08X}", joined(names[s] for s in starts)) for a, starts in o["bss"].items()]), ""])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("rom")
    parser.add_argument("--markdown", action="store_true")
    args = parser.parse_args()
    result = analyze(read_rom(args.rom))
    if args.markdown:
        print(markdown(result), end="")
    else:
        print(f"Temple scene links agree. {len(result['gates'])} gates, {len(result['columns'])} columns, "
              f"{len(result['triggers'])} triggers, {len(result['enemies'])} enemy slots, {len(result['pickups'])} pickup records.")
