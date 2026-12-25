#include "plan.h"
#include <stddef.h>
#include <stdio.h>

const RewardInfo reward_info[REWARDS] = {
    [POTION] = {"potion", "Potion", 1, -1, 2, 4, 8, 0x00},
    [FORMULA] = {"formula", "Formula", 2, -1, 5, 1, 8, 0x39},
    [EYE] = {"eye", "Eye", 3, -1, 5, 11, 8, 0x39},
    [HERBS] = {"herbs", "Herbs", 4, -1, 2, 3, 8, 0x00},
    [HEALTH_URN] = {"health-urn", "Urn of Vitality", 5, -1, 2, 0, 4, 0x73},
    [SHIELD] = {"shield", "Shield", 6, -1, 5, 6, 8, 0x39},
    [EXTRA_LIFE] = {"extra-life", "Extra life", -1, -1, 2, 5, 8, 0x00},
    [MANA] = {"mana", "Mana spark", -1, -1, 2, 2, 8, 0x00},
    [STRENGTH_URN] = {"strength-urn", "Urn of Strength", 11, -1, 4, 3, 8, 0x00},
    [POWER] = {"power-upgrade", "Power upgrade", -1, -1, 2, 3, 8, 0x00},
    [WIND_CIRCLE] = {"wind-circle", "Wind key, circle", 14, 1, 1, 3, 8, 0x00},
    [WIND_THREE_BARS] = {"wind-three-bars", "Wind key, three bars", 15, 1, 1, 5, 8, 0x00},
    [WIND_TRIANGLE] = {"wind-triangle", "Wind key, triangle", 16, 1, 1, 4, 8, 0x00},
    [EARTH_SQUARE] = {"earth-square", "Earth key, square", 17, 3, 3, 0, 8, 0x00},
    [EARTH_FOUR_SQUARE] = {"earth-four-square", "Earth key, four square", 18, 3, 3, 1, 8, 0x00},
    [EARTH_TRIANGLE] = {"earth-triangle", "Earth key, triangle", 19, 3, 3, 2, 8, 0x00},
    [WATER_THREE_BARS] = {"water-three-bars", "Water key, three bars", 21, 2, 2, 7, 8, 0x00},
    [WATER_TRIANGLE] = {"water-triangle", "Water key, triangle", 20, 2, 2, 6, 8, 0x00},
    [WATER_MOON] = {"water-moon", "Water key, moon", 22, 2, 2, 8, 8, 0x00},
    [FIRE_TRIANGLE_DOWN] = {"fire-triangle-down", "Fire key, triangle down", 23, 5, 5, 14, 8, 0x00},
    [FIRE_TWO_BARS] = {"fire-two-bars", "Fire key, two bars", 24, 5, 5, 9, 8, 0x00},
    [FIRE_TRIANGLE_UP] = {"fire-triangle-up", "Fire key, triangle up", 25, 5, 5, 4, 8, 0x00},
    [PRISON_L1] = {"prison-l1", "Prison key, level 1", 26, 4, 4, 0, 8, 0x00},
    [PRISON_L2] = {"prison-l2", "Prison key, level 2", 27, 4, 4, 1, 8, 0x00},
    [PRISON_L3] = {"prison-l3", "Prison key, level 3", 28, 4, 4, 2, 8, 0x00},
    [BRIDGE_OMEGA] = {"bridge-omega", "Bridge key, omega", 29, 8, 8, 0, 8, 0x00},
    [BRIDGE_RINGS] = {"bridge-rings", "Bridge key, rings", 30, 8, 8, 1, 8, 0x00},
    [BRIDGE_ARROW] = {"bridge-arrow", "Bridge key, arrow", 31, 8, 8, 2, 8, 0x00},
    [CRYSTAL_JATAAKA] = {"crystal-jataaka", "Crystal of Jataaka", 32, 9, 9, 1, 8, 0x00},
    [CRYSTAL_KIA] = {"crystal-kia", "Crystal of Kia", 33, 9, 9, 0, 8, 0x00},
    [CRYSTAL_SAREENA] = {"crystal-sareena", "Crystal of Sareena", 34, 9, 9, 2, 8, 0x00},
};

/* In the order of the solver, which cross-version seeds rely on. */
const WorldStage world_stages[WORLD_STAGES] = {
    {0, "Temple", 0xa0, 0xca510, 0x60, 0, 4},
    {1, "Wind", 0xa2, 0xcf160, 0x81, 4, 6},
    {2, "Water", 0xa1, 0xb4fc0, 0x75, 10, 9},
    {3, "Earth", 0x9c, 0xd8b90, 0x30, 19, 20},
    {4, "Prison", 0x9f, 0xc4c70, 0x49, 39, 10},
    {5, "Fire", 0x9d, 0xe1b80, 0x3c, 49, 16},
    {8, "Bridge", 0x9b, 0xbaf60, 0x27, 65, 10},
    {9, "Fortress", 0x9e, 0xc0330, 0x43, 75, 9},
};

const Place places[PLACES_WITH_CLEARS] = {
    /* Temple */
    {0, 0xcef6c, HERBS, 0},
    {0, 0xcef9c, HERBS, 0},
    {0, 0xcefcc, HERBS, 0},
    {0, 0xceffc, HERBS, 0},
    /* Wind */
    {1, 0xd8424, HERBS, 0},
    {1, 0xd8454, HERBS, 0},
    {1, 0xd8484, EXTRA_LIFE, 0},
    {1, 0xd84b4, WIND_CIRCLE, 0},
    {1, 0xd84e4, WIND_TRIANGLE, KEY(WIND_CIRCLE)},
    {1, 0xd8514, WIND_THREE_BARS, KEY(WIND_TRIANGLE)},
    /* Water */
    {2, 0xbab14, HEALTH_URN, 0},
    {2, 0xbab44, HEALTH_URN, KEY(WATER_MOON)},
    {2, 0xbab74, MANA, 0},
    {2, 0xbaba4, HERBS, 0},
    {2, 0xbabd4, POTION, 0},
    {2, 0xbac04, EXTRA_LIFE, 0},
    {2, 0xbac34, WATER_TRIANGLE, 0},
    {2, 0xbac64, WATER_THREE_BARS, KEY(WATER_TRIANGLE)},
    {2, 0xbac94, WATER_MOON, KEY(WATER_THREE_BARS)},
    /* Earth */
    {3, 0xe1284, EARTH_SQUARE, 0},
    {3, 0xe12b4, EARTH_FOUR_SQUARE, KEY(EARTH_SQUARE)},
    {3, 0xe12e4, EARTH_TRIANGLE, KEY(EARTH_FOUR_SQUARE)},
    {3, 0xe1314, FORMULA, 0},
    {3, 0xe1344, EXTRA_LIFE, 0},
    {3, 0xe1374, HERBS, 0},
    {3, 0xe13a4, EXTRA_LIFE, 0},
    {3, 0xe13d4, MANA, KEY(EARTH_SQUARE)},
    {3, 0xe1404, MANA, KEY(EARTH_SQUARE)},
    {3, 0xe1434, EXTRA_LIFE, KEY(EARTH_SQUARE)},
    {3, 0xe1464, HERBS, KEY(EARTH_SQUARE)},
    {3, 0xe1494, HERBS, KEY(EARTH_SQUARE)},
    {3, 0xe14c4, HERBS, KEY(EARTH_FOUR_SQUARE)},
    {3, 0xe14f4, EXTRA_LIFE, KEY(EARTH_FOUR_SQUARE)},
    {3, 0xe1524, HERBS, KEY(EARTH_FOUR_SQUARE)},
    {3, 0xe1554, HERBS, KEY(EARTH_FOUR_SQUARE)},
    {3, 0xe1584, HERBS, KEY(EARTH_FOUR_SQUARE)},
    {3, 0xe15b4, EXTRA_LIFE, KEY(EARTH_FOUR_SQUARE)},
    {3, 0xe15e4, EYE, KEY(EARTH_FOUR_SQUARE)},
    {3, 0xe1614, SHIELD, KEY(EARTH_FOUR_SQUARE)},
    /* Prison */
    {4, 0xca030, PRISON_L1, 0},
    {4, 0xca060, PRISON_L2, KEY(PRISON_L1)},
    {4, 0xca090, PRISON_L3, KEY(PRISON_L1) | KEY(PRISON_L2)},
    {4, 0xca0c0, STRENGTH_URN, KEY(PRISON_L1) | KEY(PRISON_L2)},
    {4, 0xca0f0, HERBS, 0},
    {4, 0xca120, HERBS, 0},
    {4, 0xca150, HERBS, 0},
    {4, 0xca180, HERBS, 0},
    {4, 0xca1b0, HERBS, KEY(PRISON_L1) | KEY(PRISON_L2) | KEY(PRISON_L3)},
    {4, 0xca1e0, HERBS, KEY(PRISON_L1)},
    /* Fire */
    {5, 0xe6218, POTION, 0},
    {5, 0xe6248, FORMULA, 0},
    {5, 0xe6098, HEALTH_URN, 0},
    {5, 0xe6308, HERBS, 0},
    {5, 0xe60f8, FIRE_TRIANGLE_UP, 0},
    {5, 0xe60c8, HEALTH_URN, 0},
    {5, 0xe6368, SHIELD, 0},
    {5, 0xe6338, HERBS, 0},
    {5, 0xe6278, EXTRA_LIFE, 0},
    {5, 0xe61b8, FIRE_TWO_BARS, 0},
    {5, 0xe6398, EXTRA_LIFE, 0},
    {5, 0xe62a8, EYE, 0},
    {5, 0xe62d8, POTION, 0},
    {5, 0xe63c8, HERBS, 0},
    {5, 0xe61e8, FIRE_TRIANGLE_DOWN, 0},
    {5, 0xe63f8, HERBS, 0},
    /* Bridge */
    {8, 0xbffd8, BRIDGE_OMEGA, 0},
    {8, 0xc0008, BRIDGE_RINGS, 0},
    {8, 0xc0038, BRIDGE_ARROW, 0},
    {8, 0xc0068, HEALTH_URN, 0},
    {8, 0xc0098, POTION, 0},
    {8, 0xc00c8, HERBS, 0},
    {8, 0xc00f8, EXTRA_LIFE, 0},
    {8, 0xc0128, HEALTH_URN, 0},
    {8, 0xc0158, HEALTH_URN, 0},
    {8, 0xc0188, HEALTH_URN, 0},
    /* Fortress */
    {9, 0xc4834, CRYSTAL_KIA, 0},
    {9, 0xc4864, CRYSTAL_JATAAKA, 0},
    {9, 0xc4894, CRYSTAL_SAREENA, 0},
    {9, 0xc48c4, HERBS, 0},
    {9, 0xc48f4, HERBS, 0},
    {9, 0xc4924, HERBS, 0},
    {9, 0xc4954, HERBS, 0},
    {9, 0xc4984, HERBS, 0},
    {9, 0xc49b4, HERBS, 0},
    /* The elevator in Temple has a check of its own. */
    {0, 0, HERBS, 0},
    /* Clearing a stage takes all of its keys. */
    {0, 0, HERBS, 0},
    {1, 0, HERBS, KEY(WIND_CIRCLE) | KEY(WIND_THREE_BARS) | KEY(WIND_TRIANGLE)},
    {2, 0, HERBS, KEY(WATER_THREE_BARS) | KEY(WATER_TRIANGLE) | KEY(WATER_MOON)},
    {3, 0, HERBS, KEY(EARTH_SQUARE) | KEY(EARTH_FOUR_SQUARE) | KEY(EARTH_TRIANGLE)},
    {5, 0, HERBS, KEY(FIRE_TRIANGLE_DOWN) | KEY(FIRE_TWO_BARS) | KEY(FIRE_TRIANGLE_UP)},
    {4, 0, HERBS, KEY(PRISON_L1) | KEY(PRISON_L2) | KEY(PRISON_L3)},
    {8, 0, HERBS, KEY(BRIDGE_OMEGA) | KEY(BRIDGE_RINGS) | KEY(BRIDGE_ARROW)},
};

bool reward_known(int code)
{
    return (code >= 0 && code < REWARDS) || (code >= POWER_ITEM && code < POWER_ITEM + POWERS) ||
           (code >= STAGE_ITEM && code < STAGE_ITEM + WORLD_STAGES) || (code >= TRAP_ITEM && code < TRAP_ITEM + TRAPS) ||
           code == FOREIGN || code == FOREIGN_KEY;
}

const char *reward_name(Reward reward)
{
    static const char *const ways[WORLD_STAGES] = {"The way into Temple", "The way into Wind", "The way into Water", "The way into Earth",
                                                   "The way into Prison", "The way into Fire", "The way into Bridge", "The way into Fortress"};
    static const char *const traps[TRAPS] = {"Reversed controls", "Vitality drain", "Ice loss"};
    const int code = reward;
    if (!reward_known(code)) return "Something unknown";
    if (code < REWARDS) return reward_info[code].name;
    if (code < STAGE_ITEM) return power_names[code - POWER_ITEM];
    if (code < TRAP_ITEM) return ways[code - STAGE_ITEM];
    return code < FOREIGN ? traps[code - TRAP_ITEM] : "Something for another world";
}

Reward reward_of_item(int item)
{
    for (unsigned i = 0; i < REWARDS; ++i)
        if (item > 0 && reward_info[i].item == item) return (Reward)i;
    return REWARDS;
}

const WorldStage *world_stage(int number)
{
    for (unsigned i = 0; i < WORLD_STAGES; ++i)
        if (world_stages[i].number == number) return &world_stages[i];
    return NULL;
}

int clear_place(int stage)
{
    for (int i = CLEARS; i < PLACES_WITH_CLEARS; ++i)
        if (places[i].stage == stage) return i;
    return -1;
}

void place_name(unsigned place, char *text, unsigned size)
{
    const WorldStage *stage = world_stage(places[place].stage);
    if (place >= CLEARS)
        snprintf(text, size, "%s cleared", stage->name);
    else if (place == TEMPLE_CHECK)
        snprintf(text, size, "%s elevator", stage->name);
    else
        snprintf(text, size, "%s %u", stage->name, place - stage->first + 1);
}
