"""Round trip through the native editor, then use the actual generator and inspect its slots."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import zipfile
from unittest.mock import patch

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
from Options import generate_yaml_templates  # noqa: E402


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
    extra[game]["plando_items"] = [{"item": "Potion", "location": "Temple elevator", "force": True, "from_pool": True}]
    source = folder / "advanced.yaml"
    source.write_text(yaml.safe_dump(extra))
    text, player = export(source)
    assert all(player[game][k] == v for k, v in extra[game].items())
    (players / "native.yaml").write_text(text)
    # Verify an actual shared pool, not just its syntax in a one-member group.
    partner = players / "preset0.yaml"
    other = yaml.safe_load(partner.read_text())
    other[game]["item_links"] = extra[game]["item_links"]
    source.write_text(yaml.safe_dump(other))
    partner.write_text(export(source)[0])

    # A fresh Launcher template includes name variables, world version
    # requirements, weighted booleans and custom random ranges.
    templates = folder / "templates"
    registry = worlds.AutoWorldRegister
    with patch.object(registry, "world_types", {game: registry.world_types[game]}):
        generate_yaml_templates(templates)
    paths = sorted(templates.rglob("*.yaml"))
    assert len(paths) == 4
    for i, path in enumerate(paths):
        text, player = export(path)
        assert player["requires"] == yaml.safe_load(path.read_text(encoding="utf-8-sig"))["requires"]
        new = players / f"launcher{i}.yaml"
        new.write_text(text)
        assert export(new)[1] == player
    subprocess.run([sys.executable, "Generate.py", "--player_files_path", str(players), "--outputpath", str(folder),
                    "--seed", "1701", "--plando", "items"], cwd=ap, stdin=subprocess.DEVNULL, check=True)
    with zipfile.ZipFile(next(folder.glob("AP_*.zip"))) as archive:
        name = next(path for path in archive.namelist() if path.endswith(".archipelago"))
        result = Context.decompress(archive.read(name))
        infos = result["slot_info"]
        members = next(info.group_members for info in infos.values() if info.name == "Frost")
        assert {infos[k].name for k in members} == {"Native0", "Atlas"}
        slots = {info.name: result["slot_data"][slot] for slot, info in infos.items() if not info.group_members}
        assert {f"Player{i}" for i in range(1, 5)} <= slots.keys()
        assert len(slots) == 12 and slots["Native1"]["lives"] == 10 and slots["Native2"]["powers"] == 1
        assert slots["Native3"]["goal"] == 1 and slots["Bi-Han"]["death_link_amnesty"] == 3
        assert slots["Atlas"]["powers"] == 2
        atlas = next(k for k, info in result["slot_info"].items() if info.name == "Atlas")
        from worlds.mkmsz import locations, items
        elevator = locations.LOCATION_NAME_TO_ID["Temple elevator"]
        assert result["locations"][atlas][elevator][:2] == (items.ITEM_NAME_TO_ID["Potion"], atlas)
        print("Native player YAML passed. Twelve slots, a two-player link and a planned placement checked.")
