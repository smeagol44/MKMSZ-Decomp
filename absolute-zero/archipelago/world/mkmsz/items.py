from __future__ import annotations

from collections import Counter
from typing import TYPE_CHECKING

from BaseClasses import Item, ItemClassification

from . import data
from .options import Powers, StageAccess

if TYPE_CHECKING:
    from .world import SubZeroWorld


class SubZeroItem(Item):
    game = data.GAME


def access_to(stage: str) -> str:
    return f"{stage} Access"


STAGE_ACCESS = tuple(access_to(stage) for stage in data.STAGES)
ALL_KEYS = tuple(key for keys in data.KEYS.values() for key in keys)
CONSUMABLES = (
    data.POTION,
    data.FORMULA,
    data.EYE,
    data.HERBS,
    data.HEALTH_URN,
    data.SHIELD,
    data.EXTRA_LIFE,
    data.MANA_SPARK,
    data.STRENGTH_URN,
)

# The application counts the same way: rewards from 1, single powers from 41, stages from 51, traps from 71.
ITEM_NAME_TO_ID: dict[str, int] = {
    **{name: number for number, name in enumerate((*CONSUMABLES, data.PROGRESSIVE_POWER, *ALL_KEYS), 1)},
    **{name: number for number, name in enumerate(data.POWERS, 41)},
    **{name: number for number, name in enumerate(STAGE_ACCESS, 51)},
    **{name: number for number, name in enumerate(data.TRAPS, 71)},
}

ITEM_NAME_GROUPS: dict[str, set[str]] = {
    "Keys": set(ALL_KEYS),
    "Crystals": set(data.CRYSTALS),
    **{f"{stage} Keys": set(keys) for stage, keys in data.KEYS.items()},
    "Powers": {data.PROGRESSIVE_POWER, *data.POWERS},
    "Stage Access": set(STAGE_ACCESS),
    "Consumables": set(CONSUMABLES),
    "Traps": set(data.TRAPS),
}

# What fills a place that nothing else needs. The weights are close to how often the original game has them.
FILLER_WEIGHTS: dict[str, int] = {
    data.HERBS: 8,
    data.POTION: 4,
    data.HEALTH_URN: 4,
    data.EXTRA_LIFE: 4,
    data.FORMULA: 2,
    data.EYE: 2,
    data.SHIELD: 2,
}


def classification(world: SubZeroWorld, name: str) -> ItemClassification:
    if name in ITEM_NAME_GROUPS["Keys"]:
        return ItemClassification.progression
    if name in ITEM_NAME_GROUPS["Powers"]:
        # Experience brings the powers in that mode, and then a single one is only a head start.
        if world.options.powers == Powers.option_experience or not world.options.required_powers:
            return ItemClassification.useful
        # More of them help only at the last door, so they need not be moved to the front.
        return ItemClassification.progression_deprioritized_skip_balancing
    if name in STAGE_ACCESS:
        return ItemClassification.progression
    if name in data.TRAPS:
        return ItemClassification.trap
    if name in (data.MANA_SPARK, data.STRENGTH_URN):
        return ItemClassification.useful
    return ItemClassification.filler


def create_item(world: SubZeroWorld, name: str) -> SubZeroItem:
    return SubZeroItem(name, classification(world, name), ITEM_NAME_TO_ID[name], world.player)


def filler_name(world: SubZeroWorld) -> str:
    traps = {name: weight for name, weight in world.options.trap_weights.items() if weight}
    if traps and world.random.randrange(100) < world.options.trap_chance:
        return world.random.choices(list(traps), list(traps.values()))[0]
    return world.random.choices(list(FILLER_WEIGHTS), list(FILLER_WEIGHTS.values()))[0]


def starting_stages(world: SubZeroWorld) -> list[str]:
    """The stages that are open from the start. The client gets them as starting inventory."""
    if world.options.stage_access == StageAccess.option_open:
        return []
    # A start in Fortress alone would show the end of the game first.
    return world.random.sample([stage for stage in data.STAGES if stage != "Fortress"], world.options.starting_stages.value)


def create_all_items(world: SubZeroWorld) -> None:
    names: list[str] = list(ALL_KEYS)
    if world.options.powers == Powers.option_progressive:
        names += [data.PROGRESSIVE_POWER] * len(data.POWERS)
    elif world.options.powers == Powers.option_individual:
        names += data.POWERS
    if world.options.stage_access == StageAccess.option_items:
        open_stages = starting_stages(world)
        for stage in data.STAGES:
            if stage in open_stages:
                world.push_precollected(world.create_item(access_to(stage)))
            else:
                names.append(access_to(stage))

    # The original game's consumables stay as they are, as far as there is room. Herbs give way first.
    stock = Counter(spot.stock for spots in data.STAGES.values() for spot in spots if spot.stock in CONSUMABLES)
    room = len(world.multiworld.get_unfilled_locations(world.player)) - len(names)
    rest = [name for name in CONSUMABLES if name != data.HERBS for _ in range(stock[name])]
    useful = [name for name in rest if classification(world, name) == ItemClassification.useful]
    filler = [name for name in rest if name not in useful]
    filler += [data.HERBS] * (room - len(useful) - len(filler))
    world.random.shuffle(filler)
    filler = filler[: room - len(useful)]

    traps = {name: weight for name, weight in world.options.trap_weights.items() if weight}
    if traps:
        for index in range(len(filler)):
            if world.random.randrange(100) < world.options.trap_chance:
                filler[index] = world.random.choices(list(traps), list(traps.values()))[0]

    world.multiworld.itempool += [world.create_item(name) for name in (*names, *useful, *filler)]
