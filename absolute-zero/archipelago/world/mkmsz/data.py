"""
What the world knows about the game: its stages, the places that give something, and what each place needs.

The same facts stand in Absolute Zero (absolute-zero/randomizer/world.c). An id is a number of that table plus one,
so the client needs no list of its own. absolute-zero/archipelago/tests/check_catalog.py compares the two.
"""

from __future__ import annotations

from typing import NamedTuple

GAME = "Mortal Kombat Mythologies - Sub-Zero"

# Consumables and everything else that a pickup can hold, in the order of the application's rewards.
POTION = "Potion"
FORMULA = "Formula"
EYE = "Eye"
HERBS = "Herbs"
HEALTH_URN = "Urn of Vitality"
SHIELD = "Shield"
EXTRA_LIFE = "Extra Life"
MANA_SPARK = "Mana Spark"
STRENGTH_URN = "Urn of Strength"
PROGRESSIVE_POWER = "Progressive Power"

KEYS: dict[str, tuple[str, ...]] = {
    "Wind": ("Wind Key (Circle)", "Wind Key (Three Bars)", "Wind Key (Triangle)"),
    "Earth": ("Earth Key (Square)", "Earth Key (Four Squares)", "Earth Key (Triangle)"),
    "Water": ("Water Key (Three Bars)", "Water Key (Triangle)", "Water Key (Moon)"),
    "Fire": ("Fire Key (Triangle Down)", "Fire Key (Two Bars)", "Fire Key (Triangle Up)"),
    "Prison": ("Prison Key (Level 1)", "Prison Key (Level 2)", "Prison Key (Level 3)"),
    "Bridge": ("Bridge Key (Omega)", "Bridge Key (Rings)", "Bridge Key (Arrow)"),
    "Fortress": ("Crystal of Jataaka", "Crystal of Kia", "Crystal of Sareena"),
}
CRYSTALS = KEYS["Fortress"]

# In the order in which the original game gives them.
POWERS = (
    "Ice Blast",
    "Slide",
    "Directional Ice",
    "Air Ice Blast",
    "Ice Clone",
    "Ice Shatter",
    "Super Slide",
    "Freeze on Contact",
    "Polar Blast",
)
FREEZING_POWERS = ("Ice Blast", "Directional Ice", "Air Ice Blast")
SHATTER = "Ice Shatter"

TRAPS = ("Reversed Controls Trap", "Vitality Drain Trap", "Ice Loss Trap")


class Spot(NamedTuple):
    """A pickup: what lies there in the original game, and how many of the stage's keys it takes to get there."""

    stock: str
    needs: tuple[str, ...] = ()


def _spots(*rows: str | tuple[str, ...]) -> tuple[Spot, ...]:
    return tuple(Spot(row) if isinstance(row, str) else Spot(row[0], row[1:]) for row in rows)


_CIRCLE, _BARS, _WIND_TRIANGLE = KEYS["Wind"]
_SQUARE, _FOUR, _EARTH_TRIANGLE = KEYS["Earth"]
_WATER_BARS, _WATER_TRIANGLE, _MOON = KEYS["Water"]
_DOWN, _TWO_BARS, _UP = KEYS["Fire"]
_L1, _L2, _L3 = KEYS["Prison"]
_OMEGA, _RINGS, _ARROW = KEYS["Bridge"]
_JATAAKA, _KIA, _SAREENA = CRYSTALS

# Stages in the order of the story, and their pickups in the order of the application.
STAGES: dict[str, tuple[Spot, ...]] = {
    "Temple": _spots(HERBS, HERBS, HERBS, HERBS),
    "Wind": _spots(HERBS, HERBS, EXTRA_LIFE, _CIRCLE, (_WIND_TRIANGLE, _CIRCLE), (_BARS, _WIND_TRIANGLE)),
    "Water": _spots(
        HEALTH_URN,
        (HEALTH_URN, _MOON),
        MANA_SPARK,
        HERBS,
        POTION,
        EXTRA_LIFE,
        _WATER_TRIANGLE,
        (_WATER_BARS, _WATER_TRIANGLE),
        (_MOON, _WATER_BARS),
    ),
    "Earth": _spots(
        _SQUARE,
        (_FOUR, _SQUARE),
        (_EARTH_TRIANGLE, _FOUR),
        FORMULA,
        EXTRA_LIFE,
        HERBS,
        EXTRA_LIFE,
        (MANA_SPARK, _SQUARE),
        (MANA_SPARK, _SQUARE),
        (EXTRA_LIFE, _SQUARE),
        (HERBS, _SQUARE),
        (HERBS, _SQUARE),
        (HERBS, _FOUR),
        (EXTRA_LIFE, _FOUR),
        (HERBS, _FOUR),
        (HERBS, _FOUR),
        (HERBS, _FOUR),
        (EXTRA_LIFE, _FOUR),
        (EYE, _FOUR),
        (SHIELD, _FOUR),
    ),
    "Prison": _spots(
        _L1,
        (_L2, _L1),
        (_L3, _L1, _L2),
        (STRENGTH_URN, _L1, _L2),
        HERBS,
        HERBS,
        HERBS,
        HERBS,
        (HERBS, _L1, _L2, _L3),
        (HERBS, _L1),
    ),
    "Fire": _spots(
        POTION,
        FORMULA,
        HEALTH_URN,
        HERBS,
        _UP,
        HEALTH_URN,
        SHIELD,
        HERBS,
        EXTRA_LIFE,
        _TWO_BARS,
        EXTRA_LIFE,
        EYE,
        POTION,
        HERBS,
        _DOWN,
        HERBS,
    ),
    "Bridge": _spots(
        _OMEGA, _RINGS, _ARROW, HEALTH_URN, POTION, HERBS, EXTRA_LIFE, HEALTH_URN, HEALTH_URN, HEALTH_URN
    ),
    "Fortress": _spots(_KIA, _JATAAKA, _SAREENA, HERBS, HERBS, HERBS, HERBS, HERBS, HERBS),
}
# The order in which the application counts the ends of the stages. Fortress has none: it ends the game.
CLEARS = ("Temple", "Wind", "Water", "Earth", "Fire", "Prison", "Bridge")
