"""Round trip through the native editor, then use the actual generator and inspect its slots."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import zipfile

import yaml
from check_world import link

here = Path(__file__).resolve().parents[1]
ap, editor = (Path(arg).resolve() for arg in sys.argv[1:])
os.environ["SKIP_REQUIREMENTS_UPDATE"] = "1"
link(ap)
sys.path.insert(0, str(ap))
sys.argv = sys.argv[:1]
import worlds  # noqa: E402, F401
from worlds.mkmsz import data, options  # noqa: E402
from MultiServer import Context  # noqa: E402


def export(value):
    output = subprocess.check_output([editor, value], text=True, encoding="utf-8")
    return output, yaml.safe_load(output)


with tempfile.TemporaryDirectory() as tmp:
    folder = Path(tmp)
    players = folder / "players"
    players.mkdir()
    game = data.GAME
    # Presets on the APWorld's web page differ from the example files.
    for i, preset in enumerate([{}, *options.option_presets.values()]):
        text, player = export(str(i))
        for key, typ in options.SubZeroOptions.type_hints.items():
            if key in player[game] or key in preset:
                assert typ.from_any(player[game][key]).value == preset.get(key, typ.default), key
        # Distinct names within one multiworld.
        (players / f"preset{i}.yaml").write_text(text.replace('name: "Sub-Zero"', f'name: "Native{i}"', 1))
    for example in sorted((here / "examples").glob("*.yaml")):
        text, player = export(example)
        original = yaml.safe_load(example.read_text())
        assert all(player[game][k] == v for k, v in original[game].items()), example.name
        path = players / example.name
        path.write_text(text)
        assert export(path)[1] == player
    extra = {
        "name": "Atlas", "game": game,
        game: {"stage_access": "items", "powers": "experience", "progression_balancing": 72,
               "accessibility": "minimal", "local_items": ["Crystals"], "non_local_items": ["Wind Access"],
               "start_inventory": {"Potion": 2}, "start_inventory_from_pool": {"Herbs": 1},
               "start_hints": ["Fortress Access"], "start_location_hints": ["Temple elevator"],
               "priority_locations": ["Wind cleared"], "exclude_locations": ["Earth cleared"]}}
    extra[game]["item_links"] = [{"name": "Frost", "item_pool": ["Extra Life"], "replacement_item": "Potion",
                                  "skip_if_solo": True}]
    extra[game]["plando_items"] = [{"item": "Potion", "location": "Temple elevator", "force": True, "from_pool": False}]
    source = folder / "advanced.yaml"
    source.write_text(yaml.safe_dump(extra))
    text, player = export(source)
    assert all(player[game][k] == v for k, v in extra[game].items())
    (players / "native.yaml").write_text(text)
    subprocess.run([sys.executable, "Generate.py", "--player_files_path", str(players), "--outputpath", str(folder),
                    "--seed", "1701", "--plando", "items"], cwd=ap, stdin=subprocess.DEVNULL, check=True)
    with zipfile.ZipFile(next(folder.glob("AP_*.zip"))) as archive:
        name = next(path for path in archive.namelist() if path.endswith(".archipelago"))
        result = Context.decompress(archive.read(name))
        slots = {info.name: result["slot_data"][slot] for slot, info in result["slot_info"].items()}
        assert len(slots) == 8 and slots["Native1"]["lives"] == 10 and slots["Native2"]["powers"] == 1
        assert slots["Native3"]["goal"] == 1 and slots["Bi-Han"]["death_link_amnesty"] == 3
        assert slots["Atlas"]["powers"] == 2
        atlas = next(k for k, info in result["slot_info"].items() if info.name == "Atlas")
        from worlds.mkmsz import locations, items
        elevator = locations.LOCATION_NAME_TO_ID["Temple elevator"]
        assert result["locations"][atlas][elevator][:2] == (items.ITEM_NAME_TO_ID["Potion"], atlas)
        print("Native player YAML passed. Eight slots generated and checked.")
