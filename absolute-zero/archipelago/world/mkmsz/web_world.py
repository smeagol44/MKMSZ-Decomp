from BaseClasses import Tutorial
from worlds.AutoWorld import WebWorld

from . import data
from .options import option_groups, option_presets


class SubZeroWebWorld(WebWorld):
    game = data.GAME
    theme = "ice"
    tutorials = [
        Tutorial(
            "Multiworld Setup Guide",
            "A guide to playing Mortal Kombat Mythologies: Sub-Zero with Absolute Zero in a multiworld.",
            "English",
            "setup_en.md",
            "setup/en",
            ["smeagol44"],
        )
    ]
    option_groups = option_groups
    options_presets = option_presets
