"""Decode and check the Fire stage: overlay data, scene links and lifecycle tables.

Everything printed here is read from the authenticated ROM. The checks tie
the overlay's index lists to the scene file they select from, so a wrong
reading of either side fails.

    python3 tools/sigma3_fire.py ROM [--markdown]
"""
import argparse
from collections import Counter, defaultdict
from pathlib import Path
import struct

from layout import read_rom, require, rows
import semantics
from traces.audio.trace_geometry_sound import payload

BASE, TEXT_END, BSS, END = 0x802ECE30, 0x802F10C8, 0x802F18C0, 0x802F1930
EVENTS = {0: "Hide backdrop and gradient", 1: "Exit gate", 2: "Boss entrance", 3: "Flame jet group",
          4: "Hot floor", 5: "Four-row flame cycle", 6: "Hide backdrop only"}
WINDOWS = {5: "Right limit at X", 6: "Left limit at X", 7: "Upper limit at Y", 9: "Camera flag 8009FC08",
           16: "Follow floor height", 17: "Lower stage bound", 18: "Top limit on floor"}
AWARDS = {0x800389EC: "Health urn", 0x800389BC: "Herbs", 0x8003892C: "Shield", 0x80038A1C: "Extra life",
          0x8003895C: "Eye", 0x800388FC: "Potion", 0x8003898C: "Formula", 0x802F0EBC: "Icon",
          0x800386C4: "Lever"}


class Fire:
    def __init__(self, rom):
        self.data = payload(rom, "9D")
        require(BASE + len(self.data) == BSS, "Fire file end")
        scene = payload(rom, "3A")
        offset, self.scene = 4, {}
        require(scene[:4] == bytes.fromhex("00112233"), "scene magic")
        for name, stride in (("blocks", 60), ("floors", 184), ("ropes", 184), ("triggers", 60)):
            count, = struct.unpack_from(">I", scene, offset)
            self.scene[name] = [struct.unpack_from(f">{stride // 4}i", scene, offset + 4 + i * stride) for i in range(count)]
            offset += 4 + count * stride
        objects = payload(rom, "36")
        count, = struct.unpack_from(">I", objects, 4)
        self.objects = []
        for i in range(count):
            record = objects[0x18 + 72 * i:0x18 + 72 * (i + 1)]
            self.objects.append((struct.unpack_from(">3i", record, 0x2C), struct.unpack_from(">h", record, 0x3A)[0]))

    def word(self, address):
        return struct.unpack_from(">I", self.data, address - BASE)[0]

    def signed(self, address):
        return struct.unpack_from(">i", self.data, address - BASE)[0]

    def half(self, address):
        return struct.unpack_from(">h", self.data, address - BASE)[0]

    def list(self, address):
        result = []
        while (value := self.half(address)) != -1:
            result.append(value)
            address += 2
        return result

    def references(self):
        """Direct lui-based addresses formed by this overlay's code, per function start."""
        starts = sorted(int(r["start"], 16) for r in rows("config/functions.tsv") if r["scope"] == "overlay_fire")
        found = defaultdict(set)
        upper = {}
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
    f = Fire(rom)
    blocks, floors, triggers = (f.scene[k] for k in ("blocks", "floors", "triggers"))
    out = {"counts": {k: len(v) for k, v in f.scene.items()}, "objects": len(f.objects)}
    require(out["counts"] == dict(blocks=56, floors=36, ropes=3, triggers=102), "scene counts")
    animated = {i: n for i, (_, n) in enumerate(f.objects) if n > 0}
    require(animated == {90: 31, 136: 31}, "animated scene objects")

    # Rods: seven blocks and seven model objects at the same X. The orders differ.
    rods = [f.half(0x802F10D0 + 2 * i) for i in range(7)]
    models = f.list(0x802F1110)
    require(len(models) == 7 and models[0] == 136, "rod models")
    at = {f.objects[m][0][0]: m for m in models}
    out["rods"] = [(b, *blocks[b][:2], at[min(at, key=lambda x: abs(x - blocks[b][0]))]) for b in rods]
    require(sorted(m for *_, m in out["rods"]) == sorted(models), "one model per rod block")
    require(all(abs(x - f.objects[m][0][0]) <= 1 for _, x, _, m in out["rods"]), "rod block and model X")

    fixtures = f.list(0x802F10E0)
    require(len(fixtures) == 23 and fixtures[0] == 90, "jet fixtures")
    kinds = defaultdict(list)
    for i, t in enumerate(triggers):
        flags = t[6] & 0xFFFFFFFF
        kinds[flags >> 14 & 3, flags >> 4 & 0xFF].append(i)
    require(set(k for r, k in kinds if r == 2) <= set(EVENTS), "event subtypes")
    require(set(k for r, k in kinds if r == 3) == set(WINDOWS), "window subtypes")
    out["routes"] = {route: {k: v for (r, k), v in sorted(kinds.items()) if r == route} for route in range(4)}

    rows3 = [[f.half(0x802F16E4 + 2 * (3 * i + j)) for j in range(3)] for i in range(4)]
    require(sorted(sum(rows3, [])) == list(range(72, 84)), "flame rows")
    out["rows"] = [(row, [(triggers[i][0], triggers[i][1]) for i in row]) for row in rows3]
    out["groups"] = []
    emitters = set()
    for i in kinds[2, 3]:
        count, indices = triggers[i][7], triggers[i][8:11]
        used = indices[:count]
        emitters |= {triggers[j][0] for j in used}
        out["groups"].append((i, triggers[i][0], count, [(j, triggers[j][0], triggers[j][1]) for j in used]))
    positions = {f.objects[m][0][0] for m in fixtures}
    out["fixtures"] = (len(fixtures), len(positions), sorted(emitters - positions), sorted(positions - emitters))

    steps = {}
    for count, address, size in ((1, 0x802F17B0, 2), (2, 0x802F17C4, 5), (3, 0x802F17F8, 8)):
        steps[count] = []
        while True:
            row = [f.half(address + 2 * i) for i in range(5)]
            address += 10
            steps[count].append((row[:3], row[3], row[4]))
            if not row[4]:
                break
    out["steps"] = steps

    def group(address):
        result = []
        while f.word(address):
            objects, floor, walls = (f.list(f.word(address + 4 * i)) for i in range(3))
            result.append((objects, floor, walls))
            address += 12
        return result
    out["platforms"], out["gate"] = group(0x802F1738), group(0x802F1768)
    require([p[1] for p in out["platforms"]] == [[11], [24], [30]] and out["gate"][0][1] == [], "moving floors")
    out["bobbing"] = [(floor, f.list(a), block) for floor, a, block in
                      ((15, 0x802F1780, 36), (31, 0x802F1790, 37), (16, 0x802F17A0, 38))]
    for floor, objects, block in out["bobbing"]:
        require(abs(blocks[block][0] - floors[floor][0]) <= 3, "bobbing block X")
    out["pickups"] = []
    for i in range(19):
        r = struct.unpack_from(">12i", f.data, 0x802F1348 + 48 * i - BASE)
        out["pickups"].append((i, AWARDS[r[6] & 0xFFFFFFFF], r[5], r[0] >> 8, r[1] >> 8, r[4]))
    require([p[2] for p in out["pickups"] if p[1] == "Lever"] == [0, 1, 2], "lever parameters")

    refs = f.references()
    known = {0x802F12C8: "fourth emitter", 0x802F16D8: "halfwords 0 to 5 before the flame rows"}
    out["unreferenced"] = [(a, label) for a, label in known.items() if a not in refs]
    # The remaining words of the cleared region with a single writer and no reader.
    out["bss"] = {a: sorted(s) for a, s in sorted(refs.items()) if BSS <= a < END}
    out["floors"], out["blocks"], out["triggers"] = floors, blocks, triggers
    return out


def table(headings, data):
    lines = ["| " + " | ".join(headings) + " |", "|" + "---|" * len(headings)]
    return "\n".join(lines + ["| " + " | ".join(map(str, row)) + " |" for row in data])


def index(scope="overlay_fire"):
    """Every function of a stage with its reviewed contract, from the ledgers."""
    manifest = {(r["scope"], r["start"]): r for r in rows("config/functions.tsv") if r["status"] == "match"}
    reviews = semantics.reviews(sorted(Path("config/semantics").glob("*.tsv")), manifest)
    for r in sorted((r for r in rows("config/functions.tsv") if r["scope"] == scope), key=lambda r: r["start"]):
        review = reviews.get((r["scope"], r["start"]), {})
        yield (r["start"], r["name"], f"{r['unit']}.c", int(r["end"], 16) - int(r["start"], 16),
               review.get("class", "unclassified"), review.get("contract", "-"))


def markdown(o):
    names = {int(r["start"], 16): r["name"] for r in rows("config/functions.tsv") if r["scope"] == "overlay_fire"}
    joined = lambda values: ", ".join(map(str, values)) or "none"  # noqa: E731
    parts = ["# Fire stage catalog", "",
             "Generated by `python3 tools/sigma3_fire.py ROM --markdown`. Positions are world units.",
             "Y grows downward. Findings and evidence are in [Sigma III](sigma3.md).", "", "## Functions", "",
             table(("Start", "Name", "Unit", "Bytes", "Review", "Contract"), index()), "",
             "## Scene file 3A", "",
             "Blocks, floors, ropes and triggers: " + joined(f"{v} {k}" for k, v in o["counts"].items()) +
             f". Scene file 36 has {o['objects']} objects, of which 90 and 136 hold the only two animations (31 frames each).",
             "", "## Triggers", ""]
    listing = []
    for route, label, meaning in ((2, "Event", EVENTS), (3, "Window", WINDOWS)):
        for kind, members in o["routes"][route].items():
            listing.append((label, kind, meaning[kind], len(members), joined(members)))
    for route, label in ((0, "Stub"), (1, "Skipped")):
        for kind, members in o["routes"][route].items():
            listing.append((label, kind, "No action" if route else "Calls the empty handler", len(members), joined(members)))
    parts += [table(("Route", "Subtype", "Effect", "Count", "Trigger indices"), listing), "",
              "## Flame jet groups", "",
              table(("Trigger", "Trigger X", "Jets", "Jet trigger, X, Y"),
                    [(i, x, n, "; ".join(f"{j}: {a}, {b}" for j, a, b in jets)) for i, x, n, jets in o["groups"]]), "",
              "Sequence per jet count. Each step lists the jets that burn and its length in two-tick passes.", "",
              table(("Jets", "Steps"), [(n, "; ".join(
                  f"{joined(i for i, on in enumerate(bits) if on)} for {ticks}" for bits, ticks, _ in steps))
                  for n, steps in o["steps"].items()]), "",
              "## Four-row flame cycle", "",
              table(("Row", "Triggers", "Positions"), [(i, joined(row), "; ".join(f"{x}, {y}" for x, y in at))
                                                       for i, (row, at) in enumerate(o["rows"])]), "",
              "## Spiked rods", "", table(("Block", "X", "Y", "Model object"), o["rods"]), "", "## Moving geometry", "",
              table(("Process", "Floors", "Floor X, Y", "Objects", "Blocks"),
                    [(f"Switch platform {i}", joined(fl), "; ".join(f"{o['floors'][k][0]}, {o['floors'][k][1]}" for k in fl),
                      joined(ob), joined(w)) for i, (ob, fl, w) in enumerate(o["platforms"])] +
                    [("Exit gate", "none", "-", joined(o["gate"][0][0]), joined(o["gate"][0][2]))] +
                    [(f"Bobbing platform {i}", fl, f"{o['floors'][fl][0]}, {o['floors'][fl][1]}", joined(ob), bl)
                     for i, (fl, ob, bl) in enumerate(o["bobbing"])]), "",
              "## Pickup slots", "", table(("Slot", "Record", "Parameter", "X", "Y", "Kind"), o["pickups"]), "",
              "## Overlay state 802F18C0 to 802F192F", "",
              table(("Address", "Functions with a direct reference"),
                    [(f"{a:08X}", joined(names[s] for s in starts)) for a, starts in o["bss"].items()]), "",
              "Data without a direct reference in the overlay: " +
              joined(f"{a:08X} ({label})" for a, label in o["unreferenced"]) + ".", ""]
    return "\n".join(parts)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("rom")
    parser.add_argument("--markdown", action="store_true")
    args = parser.parse_args()
    result = analyze(read_rom(args.rom))
    if args.markdown:
        print(markdown(result), end="")
    else:
        routes = Counter({k: sum(map(len, v.values())) for k, v in result["routes"].items()})
        print(f"Fire scene links agree. {routes[2]} event and {routes[3]} window triggers, "
              f"{len(result['groups'])} jet groups, {len(result['rods'])} rods, 7 moving groups, 19 pickup slots.")
        print("Jet X without a fixture:", result["fixtures"][2], "Fixture X without a jet:", result["fixtures"][3])
