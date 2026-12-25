from __future__ import annotations

from dataclasses import dataclass
from typing import Any

from Options import (
    Choice,
    DeathLink,
    DefaultOnToggle,
    OptionCounter,
    OptionGroup,
    PerGameCommonOptions,
    Range,
    StartInventoryPool,
    Toggle,
)

from . import data


class Goal(Choice):
    """
    What it takes to complete your goal.

    Fortress: win the final battle against Shinnok.
    All Stages: win it, and clear the seven other stages, too, in any order.
    """

    display_name = "Goal"
    option_fortress = 0
    option_all_stages = 1
    default = option_fortress


class RequiredPowers(Range):
    """
    How many of the nine powers you need to open the way to the final battle.
    The original game asks for the experience of about eight.

    If powers come with experience, you need the experience at which the original game gives that many.
    """

    display_name = "Required Powers"
    range_start = 0
    range_end = 9
    default = 7


class StageAccess(Choice):
    """
    Open: all eight stages are open from the start.
    Items: a stage opens when you receive its access item, for example "Wind Access". You start with a few of them.
    """

    display_name = "Stage Access"
    option_open = 0
    option_items = 1
    default = option_open


class StartingStages(Range):
    """
    How many stages are open from the start, if stages open with items. Which ones is random, but never Fortress.
    """

    display_name = "Starting Stages"
    range_start = 1
    range_end = 7
    default = 2


class Powers(Choice):
    """
    How you get your nine powers.

    Progressive: nine Progressive Power items. Each one gives the next power in the order of the original game,
    or in a random order if Shuffled Power Order is on.
    Individual: every power is an item of its own, such as "Ice Clone".
    Experience: as in the original game, by defeating enemies. There are no items for them.
    """

    display_name = "Powers"
    option_progressive = 0
    option_individual = 1
    option_experience = 2
    default = option_progressive


class ShuffledPowerOrder(Toggle):
    """
    Powers come in a random order, with Progressive Power items as well as with experience.
    Without effect if every power is an item of its own.
    """

    display_name = "Shuffled Power Order"


class ShuffledEnemies(Toggle):
    """
    Other opponents wait in the stages.
    """

    display_name = "Shuffled Enemies"


class Difficulty(Choice):
    """
    Strength of the opponents, as in the options of the original game.
    """

    display_name = "Difficulty"
    option_very_easy = 0
    option_easy = 1
    option_medium = 2
    option_hard = 3
    option_very_hard = 4
    default = option_medium


class Lives(Range):
    """
    Lives for each continue. When all lives and continues are used up you are back at the stage map with new ones,
    and you keep everything that you found.
    """

    display_name = "Lives"
    range_start = 1
    range_end = 10
    default = 5


class Continues(Range):
    """
    How often you go on at the last checkpoint after the lives are used up, before you are back at the stage map.
    """

    display_name = "Continues"
    range_start = 0
    range_end = 5
    default = 3


class KeepHealth(DefaultOnToggle):
    """
    Health carries over from stage to stage, as in the original game.
    """

    display_name = "Keep Health"


class TrapChance(Range):
    """
    Percentage chance that any given filler item is a trap instead.
    """

    display_name = "Trap Chance"
    range_start = 0
    range_end = 100
    default = 0


class TrapWeights(OptionCounter):
    """
    How often each kind of trap comes, compared with the others.

    Reversed Controls Trap: left and right change places for 20 seconds.
    Vitality Drain Trap: you lose half of your health.
    Ice Loss Trap: your ice is used up.
    """

    display_name = "Trap Weights"
    min = 0
    max = 100
    valid_keys = data.TRAPS
    default = {name: 10 for name in data.TRAPS}


class DeathLinkAmnesty(Range):
    """
    How many lives you lose before a death is sent to the others. Only with DeathLink.
    """

    display_name = "DeathLink Amnesty"
    range_start = 1
    range_end = 20
    default = 1


@dataclass
class SubZeroOptions(PerGameCommonOptions):
    goal: Goal
    required_powers: RequiredPowers
    stage_access: StageAccess
    starting_stages: StartingStages
    powers: Powers
    shuffled_power_order: ShuffledPowerOrder
    shuffled_enemies: ShuffledEnemies
    difficulty: Difficulty
    lives: Lives
    continues: Continues
    keep_health: KeepHealth
    trap_chance: TrapChance
    trap_weights: TrapWeights
    death_link: DeathLink
    death_link_amnesty: DeathLinkAmnesty
    start_inventory_from_pool: StartInventoryPool


option_groups = [
    OptionGroup("Goal", [Goal, RequiredPowers]),
    OptionGroup("Stages and Powers", [StageAccess, StartingStages, Powers, ShuffledPowerOrder]),
    OptionGroup("Opponents and Lives", [ShuffledEnemies, Difficulty, Lives, Continues, KeepHealth]),
    OptionGroup("Traps", [TrapChance, TrapWeights]),
    OptionGroup("DeathLink", [DeathLink, DeathLinkAmnesty]),
]

option_presets: dict[str, dict[str, Any]] = {
    "First time": {
        "difficulty": Difficulty.option_easy,
        "required_powers": 5,
        "lives": 10,
        "continues": 5,
        "keep_health": False,
    },
    "Locked stages": {
        "stage_access": StageAccess.option_items,
        "starting_stages": 2,
        "powers": Powers.option_individual,
    },
    "The long way": {
        "goal": Goal.option_all_stages,
        "required_powers": 9,
        "stage_access": StageAccess.option_items,
        "starting_stages": 1,
        "shuffled_power_order": True,
        "shuffled_enemies": True,
        "difficulty": Difficulty.option_hard,
        "trap_chance": 25,
    },
}
