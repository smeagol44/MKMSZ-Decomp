from __future__ import annotations

from typing import TYPE_CHECKING

from BaseClasses import Region
from rule_builder.rules import CanReachLocation, Has, HasAll, HasFromListUnique, Rule, True_

from . import data
from .items import access_to
from .locations import FINAL_BATTLE, LOCATIONS, VICTORY, clear_name
from .options import Goal, Powers, StageAccess

if TYPE_CHECKING:
    from .world import SubZeroWorld


def create_regions(world: SubZeroWorld) -> None:
    menu = Region(world.origin_region_name, world.player, world.multiworld)
    world.multiworld.regions.append(menu)
    for stage in data.STAGES:
        region = Region(stage, world.player, world.multiworld)
        world.multiworld.regions.append(region)
        menu.connect(region, f"Stage map to {stage}")


def enough_powers(world: SubZeroWorld) -> Rule:
    """For the last door. Experience is earned in every stage, so that alone never holds anybody up."""
    needed = world.options.required_powers.value
    if not needed or world.options.powers == Powers.option_experience:
        return True_()
    if world.options.powers == Powers.option_progressive:
        return Has(data.PROGRESSIVE_POWER, count=needed)
    return HasFromListUnique(*data.POWERS, count=needed)


def set_all_rules(world: SubZeroWorld) -> None:
    if world.options.stage_access == StageAccess.option_items:
        for stage in data.STAGES:
            world.set_rule(world.get_entrance(f"Stage map to {stage}"), Has(access_to(stage)))
    for name, (_, needs) in LOCATIONS.items():
        if needs:
            world.set_rule(world.get_location(name), HasAll(*needs))
    world.set_rule(world.get_location(FINAL_BATTLE), HasAll(*data.CRYSTALS) & enough_powers(world))

    goal: Rule = Has(VICTORY)
    if world.options.goal == Goal.option_all_stages:
        for stage in data.CLEARS:
            goal = goal & CanReachLocation(clear_name(stage))
    world.set_completion_rule(goal)
