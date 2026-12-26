"""Build-time vocabulary for the YAML editor. No Archipelago installation needed."""
import json
from pathlib import Path
import runpy
import sys

data = runpy.run_path(str(Path(__file__).parent / "world/mkmsz/data.py"))
keys, stages = data["KEYS"], data["STAGES"]
items = [data[key] for key in ("POTION", "FORMULA", "EYE", "HERBS", "HEALTH_URN", "SHIELD", "EXTRA_LIFE",
                              "MANA_SPARK", "STRENGTH_URN", "PROGRESSIVE_POWER")]
items.extend(name for group in keys.values() for name in group)
items.extend(data["POWERS"])
items.extend(data["TRAPS"])
items.extend(f"{stage} Access" for stage in stages)
groups = ["Keys", "Crystals", "Powers", "Stage Access", "Consumables", "Traps", *(f"{stage} Keys" for stage in keys)]
places = ["Temple elevator", *(f"{stage} cleared" for stage in data["CLEARS"])]
for stage, spots in stages.items():
    for i, spot in enumerate(spots, 1):
        stock = spot.stock
        if stage != "Fortress" and stock in keys.get(stage, ()):
            stock = stock.split("(")[1][:-1] + " Key"
        places.append(f"{stage} {i} ({stock})")

with Path(sys.argv[1]).open("w", encoding="utf-8") as output:
    for label, values in (("items", items), ("groups", groups), ("places", places), ("areas", [*stages, "Stage Clears"])):
        print(f"static const char *const {label}[] = {{", file=output)
        for value in values:
            print("    " + json.dumps(value) + ",", file=output)
        print("};", file=output)
    memberships = {"Keys": [v for group in keys.values() for v in group], "Crystals": data["CRYSTALS"],
                   "Powers": [data["PROGRESSIVE_POWER"], *data["POWERS"]], "Stage Access": [f"{s} Access" for s in stages],
                   "Consumables": items[:9], "Traps": data["TRAPS"], **{f"{s} Keys": v for s, v in keys.items()}}
    print("static const struct { const char *group, *item; } members[] = {", file=output)
    for group, names in memberships.items():
        for name in names:
            print("    {" + json.dumps(group) + ", " + json.dumps(name) + "},", file=output)
    print("};", file=output)
