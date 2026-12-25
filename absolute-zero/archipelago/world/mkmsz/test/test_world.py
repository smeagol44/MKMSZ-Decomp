from collections import Counter

from BaseClasses import ItemClassification

from .. import data
from ..items import ALL_KEYS, ITEM_NAME_TO_ID, STAGE_ACCESS
from ..locations import ELEVATOR, FINAL_BATTLE, LOCATION_NAME_TO_ID, clear_name
from .bases import SubZeroTestBase


class TestDefault(SubZeroTestBase):
    def test_numbers_are_those_of_the_client(self) -> None:
        self.assertEqual(len(LOCATION_NAME_TO_ID), 92)
        self.assertEqual(LOCATION_NAME_TO_ID["Temple 1 (Herbs)"], 1)
        self.assertEqual(LOCATION_NAME_TO_ID["Wind 4 (Circle Key)"], 8)
        self.assertEqual(LOCATION_NAME_TO_ID["Fortress 9 (Herbs)"], 84)
        self.assertEqual(LOCATION_NAME_TO_ID[ELEVATOR], 85)
        self.assertEqual(LOCATION_NAME_TO_ID["Bridge cleared"], 92)
        self.assertEqual(ITEM_NAME_TO_ID["Wind Key (Circle)"], 11)
        self.assertEqual(ITEM_NAME_TO_ID["Crystal of Sareena"], 31)

    def test_pool(self) -> None:
        pool = Counter(item.name for item in self.multiworld.itempool)
        self.assertEqual(pool.total(), 92)
        self.assertEqual({pool[key] for key in ALL_KEYS}, {1})
        self.assertEqual(pool[data.PROGRESSIVE_POWER], 9)
        self.assertEqual(pool[data.MANA_SPARK], 3)
        self.assertFalse(any(pool[name] for name in (*STAGE_ACCESS, *data.TRAPS)))

    def test_keys_open_in_order(self) -> None:
        self.assertTrue(self.can_reach_location("Wind 4 (Circle Key)"))
        self.assertAccessDependency(["Water 9 (Moon Key)"], [["Water Key (Three Bars)"]], only_check_listed=True)
        self.assertAccessDependency(
            [clear_name("Prison")], [list(data.KEYS["Prison"])], only_check_listed=True
        )

    def test_victory(self) -> None:
        self.collect_by_name(data.CRYSTALS)
        powers = self.get_items_by_name(data.PROGRESSIVE_POWER)
        needed = self.world.options.required_powers.value
        self.collect(powers[: needed - 1])
        self.assertFalse(self.can_reach_location(FINAL_BATTLE))
        self.assertBeatable(False)
        self.collect(powers[needed - 1])
        self.assertBeatable(True)

    def test_slot_data(self) -> None:
        slot = self.world.fill_slot_data()
        self.assertEqual(slot["format"], 1)
        self.assertRegex(slot["seed"], r"^[0-9A-F]{16}$")
        self.assertEqual(slot["power_order"], list(range(9)))
        self.assertTrue(all(isinstance(value, (int, str, list)) for value in slot.values()))


class TestAllStages(SubZeroTestBase):
    options = {"goal": "all_stages", "powers": "individual", "required_powers": 9}

    def test_victory_takes_everything(self) -> None:
        self.collect_all_but(["Bridge Key (Omega)", "Victory"])
        self.assertTrue(self.can_reach_location(FINAL_BATTLE))
        self.assertBeatable(False)
        self.collect_by_name("Bridge Key (Omega)")
        self.collect(self.multiworld.get_location(FINAL_BATTLE, self.player).item)
        self.assertBeatable(True)

    def test_every_power_counts_once(self) -> None:
        pool = Counter(item.name for item in self.multiworld.itempool)
        self.assertEqual({pool[name] for name in data.POWERS}, {1})
        self.assertEqual(pool[data.PROGRESSIVE_POWER], 0)
        self.assertAccessDependency([FINAL_BATTLE], [[data.POWERS[0]]], only_check_listed=True)


class TestStageAccess(SubZeroTestBase):
    options = {"stage_access": "items", "starting_stages": 1}

    def test_one_stage_is_open(self) -> None:
        given = [item.name for item in self.multiworld.precollected_items[self.player]]
        self.assertEqual(len(given), 1)
        self.assertIn(given[0], STAGE_ACCESS)
        self.assertNotEqual(given[0], "Fortress Access")
        pool = Counter(item.name for item in self.multiworld.itempool)
        self.assertEqual(sum(pool[name] for name in STAGE_ACCESS), 7)

    def test_closed_stage(self) -> None:
        self.assertFalse(self.can_reach_location("Fortress 1 (Crystal of Kia)"))
        self.collect_by_name("Fortress Access")
        self.assertTrue(self.can_reach_location("Fortress 1 (Crystal of Kia)"))


class TestExperience(SubZeroTestBase):
    options = {"powers": "experience", "shuffled_power_order": True}

    def test_only_crystals_hold_up_the_end(self) -> None:
        self.assertFalse(any(item.name in data.POWERS for item in self.multiworld.itempool))
        self.collect_by_name(data.CRYSTALS)
        self.assertBeatable(True)

    def test_order(self) -> None:
        order = self.world.power_order
        self.assertEqual(sorted(order), list(range(9)))
        self.assertLess(min(order.index(power) for power in (0, 2, 3)), order.index(5))


class TestTraps(SubZeroTestBase):
    options = {"trap_chance": 100, "trap_weights": {"Ice Loss Trap": 1}}

    def test_only_filler_becomes_a_trap(self) -> None:
        pool = Counter(item.name for item in self.multiworld.itempool)
        self.assertEqual(pool["Ice Loss Trap"], 92 - 21 - 9 - 4)
        self.assertFalse(any(item.classification == ItemClassification.filler for item in self.multiworld.itempool))
        self.assertEqual(self.world.get_filler_item_name(), "Ice Loss Trap")


class TestNoTraps(SubZeroTestBase):
    options = {"trap_chance": 100, "trap_weights": {}}

    def test_no_weights(self) -> None:
        self.assertFalse(any(item.trap for item in self.multiworld.itempool))
