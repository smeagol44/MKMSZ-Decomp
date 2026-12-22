"""Check the native fighter/1 binding after the portable manifest validator."""
import argparse
import json
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
import aurora_character as base

Error = base.ManifestError
TABLES = {"animations", "sounds", "strikes", "combos", "specials", "reactions", "throws", "kinds"}


def fields(row, keys):
    if type(row) is not dict or row.keys() != set(keys.split()):
        raise Error(f"expected exactly {keys}")


def integer(value, limit=65536):
    if type(value) is not int or not 0 <= value < limit:
        raise Error(f"expected integer in [0, {limit})")
    return value


def validate(manifest):
    """A kind is a dense native profile row, never a target address or kind ID."""
    if not isinstance(manifest, dict) or any(
            type(manifest.get(k)) is not list for k in ("sources", "resources", "moves")):
        raise Error("expected source, resource and move lists")
    try:
        base.validate(manifest)
    except (KeyError, TypeError) as exc:
        raise Error("malformed manifest value") from exc
    binding = manifest.get("targets", {}).get("native")
    if not isinstance(binding, dict) or binding.keys() != TABLES | {"profile"}:
        raise Error("incomplete fighter binding")
    if binding["profile"] != "fighter/1":
        raise Error("unknown binding version")
    for name in TABLES:
        values = binding[name]
        if type(values) is not list or len(values) > 65536 or (not values and name != "sounds"):
            raise Error(f"invalid {name} table")
    resources = {r["id"] for r in manifest["resources"]}
    for bank in ("animations", "sounds"):
        for entry in binding[bank]:
            if not isinstance(entry, str) or entry not in resources:
                raise Error(f"unknown {bank} resource")
    moves = manifest["moves"]
    if not 0 < len(moves) <= 65536:
        raise Error("invalid move count")

    def ref(table, index):
        records = moves if table == "moves" else binding[table]
        return records[integer(index, len(records))]

    for move in moves:
        for step in move["program"]:
            if step["op"] == "play_animation":
                ref("animations", step["slot"])
            if step["op"] == "play_sound":
                ref("sounds", step["sound"])
    for row in binding["strikes"]:
        fields(row, "move step")
        program = ref("moves", row["move"])["program"]
        if program[integer(row["step"], len(program))]["op"] != "strike_box":
            raise Error("strike must select a strike_box")
    for row in binding["combos"]:
        fields(row, "from to")
        ref("moves", row["from"])
        ref("moves", row["to"])
    for row in binding["specials"]:
        fields(row, "move minimum_tier mana_on_entry cleanup")
        ref("moves", row["move"])
        integer(row["minimum_tier"])
        integer(row["mana_on_entry"])
        if row["cleanup"] != "release-and-restore":
            raise Error("missing cancellation contract")
    for row in binding["reactions"]:
        fields(row, "slot ticks")
        ref("animations", row["slot"])
        integer(row["ticks"])
    for row in binding["throws"]:
        fields(row, "slot victim_slot release_tick")
        ref("animations", row["slot"])
        ref("animations", row["victim_slot"])
        integer(row["release_tick"])
    for index, kind in enumerate(binding["kinds"]):
        fields(kind, "kind idle move strike combo special reaction throw enemy_move")
        if integer(kind["kind"]) != index:
            raise Error("missing or reordered kind")
        ref("animations", kind["idle"])
        ref("moves", kind["enemy_move"])
        for key in ("move", "strike", "combo", "special", "reaction", "throw"):
            ref(key + "s", kind[key])
    return binding


def unique(pairs):
    result = dict(pairs)
    if len(result) != len(pairs):
        raise Error("duplicate property")
    return result


def load(path):
    manifest = json.loads(path.read_text(encoding="utf-8"), object_pairs_hook=unique)
    validate(manifest)
    return manifest


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("manifest", type=Path)
    parser.add_argument("sources", nargs="*", type=Path)
    args = parser.parse_args()
    try:
        data = load(args.manifest)
        print(data["id"], "fighter/1 valid")
        if args.sources:
            resolved, key = base.resolve(data, [p.read_bytes() for p in args.sources])
            print(len(resolved), "resources verified in memory", key)
    except (ValueError, OSError) as exc:
        parser.error(str(exc))
