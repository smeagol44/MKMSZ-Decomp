from __future__ import annotations

from typing import TYPE_CHECKING

from BaseClasses import ItemClassification, Location

from . import data, items

if TYPE_CHECKING:
    from .world import SubZeroWorld

VICTORY = "Victory"
FINAL_BATTLE = "Shinnok Defeated"
ELEVATOR = "Temple elevator"


class SubZeroLocation(Location):
    game = data.GAME


def pickup_name(stage: str, number: int) -> str:
    """The number that the application shows, and what lies there in the original game."""
    stock = data.STAGES[stage][number - 1].stock
    if stock in data.KEYS.get(stage, ()) and stage != "Fortress":
        stock = stock[stock.index("(") + 1 : -1] + " Key"
    return f"{stage} {number} ({stock})"


def clear_name(stage: str) -> str:
    return f"{stage} cleared"


# location -> the stage it is in and what it needs
LOCATIONS: dict[str, tuple[str, tuple[str, ...]]] = {
    **{
        pickup_name(stage, number): (stage, spot.needs)
        for stage, spots in data.STAGES.items()
        for number, spot in enumerate(spots, 1)
    },
    ELEVATOR: ("Temple", ()),
    # The end of a stage lies behind all of its keys.
    **{clear_name(stage): (stage, data.KEYS.get(stage, ())) for stage in data.CLEARS},
}
LOCATION_NAME_TO_ID: dict[str, int] = {name: number for number, name in enumerate(LOCATIONS, 1)}

LOCATION_NAME_GROUPS: dict[str, set[str]] = {
    **{stage: {name for name, (where, _) in LOCATIONS.items() if where == stage} for stage in data.STAGES},
    "Stage Clears": {clear_name(stage) for stage in data.CLEARS},
}


def create_all_locations(world: SubZeroWorld) -> None:
    for name, (stage, _) in LOCATIONS.items():
        region = world.get_region(stage)
        region.locations.append(SubZeroLocation(world.player, name, LOCATION_NAME_TO_ID[name], region))
    fortress = world.get_region("Fortress")
    end = SubZeroLocation(world.player, FINAL_BATTLE, None, fortress)
    end.place_locked_item(items.SubZeroItem(VICTORY, ItemClassification.progression, None, world.player))
    fortress.locations.append(end)
