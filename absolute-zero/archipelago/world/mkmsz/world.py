from collections.abc import Mapping
from typing import Any, ClassVar

from worlds.AutoWorld import World

from . import data, items, locations, options, rules, web_world

# The client refuses slot data with a higher number than it knows. Raise it when an old client would play wrongly.
SLOT_DATA_FORMAT = 1


class SubZeroWorld(World):
    """
    Mortal Kombat Mythologies: Sub-Zero tells what happened before the second tournament. Sub-Zero walks through temples,
    prisons and the realms of the four elements to Shinnok's fortress. He finds keys and herbs on the way,
    and his powers over the ice grow.
    """

    game = data.GAME
    web = web_world.SubZeroWebWorld()
    options_dataclass = options.SubZeroOptions
    options: options.SubZeroOptions
    origin_region_name = "Stage map"

    item_name_to_id: ClassVar = items.ITEM_NAME_TO_ID
    location_name_to_id: ClassVar = locations.LOCATION_NAME_TO_ID
    item_name_groups: ClassVar = items.ITEM_NAME_GROUPS
    location_name_groups: ClassVar = locations.LOCATION_NAME_GROUPS

    power_order: list[int]
    game_seed: str

    def generate_early(self) -> None:
        self.game_seed = f"{self.random.getrandbits(64):016X}"
        self.power_order = list(range(len(data.POWERS)))
        if self.options.shuffled_power_order:
            freezing = [data.POWERS.index(name) for name in data.FREEZING_POWERS]
            shatter = data.POWERS.index(data.SHATTER)
            # Something has to freeze an opponent before Ice Shatter is of any use.
            while True:
                self.random.shuffle(self.power_order)
                if any(self.power_order.index(power) < self.power_order.index(shatter) for power in freezing):
                    break

    def create_regions(self) -> None:
        rules.create_regions(self)
        locations.create_all_locations(self)

    def set_rules(self) -> None:
        rules.set_all_rules(self)

    def create_items(self) -> None:
        items.create_all_items(self)

    def create_item(self, name: str) -> items.SubZeroItem:
        return items.create_item(self, name)

    def get_filler_item_name(self) -> str:
        return items.filler_name(self)

    def fill_slot_data(self) -> Mapping[str, Any]:
        return {
            "format": SLOT_DATA_FORMAT,
            "seed": self.game_seed,
            "power_order": self.power_order,
            **self.options.as_dict(
                "goal",
                "required_powers",
                "stage_access",
                "powers",
                "shuffled_enemies",
                "difficulty",
                "lives",
                "continues",
                "keep_health",
                "death_link",
                "death_link_amnesty",
            ),
        }
