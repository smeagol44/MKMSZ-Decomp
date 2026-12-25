#ifndef AZ_WORLD_H
#define AZ_WORLD_H
/* What the Randomizer knows about the game: rewards, the places that give
 * them, and what each place needs. Places and requirements are established in
 * the MKMSZ-Randomizer catalog; offsets are into the clean USA Rev. 0 image. */
#include <stdbool.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    POTION, FORMULA, EYE, HERBS, HEALTH_URN, SHIELD, EXTRA_LIFE, MANA, STRENGTH_URN, POWER,
    /* Everything from here on opens something. */
    WIND_CIRCLE, WIND_THREE_BARS, WIND_TRIANGLE, EARTH_SQUARE, EARTH_FOUR_SQUARE, EARTH_TRIANGLE,
    WATER_THREE_BARS, WATER_TRIANGLE, WATER_MOON, FIRE_TRIANGLE_DOWN, FIRE_TWO_BARS, FIRE_TRIANGLE_UP,
    PRISON_L1, PRISON_L2, PRISON_L3, BRIDGE_OMEGA, BRIDGE_RINGS, BRIDGE_ARROW,
    CRYSTAL_JATAAKA, CRYSTAL_KIA, CRYSTAL_SAREENA,
    REWARDS, FIRST_KEY = WIND_CIRCLE, STAGE_KEYS = REWARDS - FIRST_KEY
} Reward;
/* What only a multiworld has among its rewards (archipelago/): one certain
 * power, the way into a stage, a trap, each in the order of its own table, and
 * what belongs to another player. The second kind of those opens something. */
enum { POWER_ITEM = 40, STAGE_ITEM = 50, TRAP_ITEM = 70, TRAPS = 3, FOREIGN = 100, FOREIGN_KEY };
typedef enum { TRAP_REVERSED, TRAP_VITALITY, TRAP_ICE } Trap;
/* Whether the number is a reward at all. */
bool reward_known(int code);
/* "Potion", "Slide", "The way into Wind". */
const char *reward_name(Reward reward);
#define KEY(reward) (1u << ((reward) - FIRST_KEY))
enum { ALL_KEYS = (1 << STAGE_KEYS) - 1 };

typedef struct {
    const char *key, *name;
    int item;         /* the game's inventory number, or -1 */
    int stage;        /* where a key belongs, or -1 */
    /* The stock pickup whose picture it has, and the packed file of its
     * frames if they are not in the stage's own resources. */
    uint8_t donor_stage, donor_index, frames, package;
} RewardInfo;
extern const RewardInfo reward_info[REWARDS];
/* The game's inventory number back to a reward, or REWARDS. */
Reward reward_of_item(int item);

/* Stages in the order of the story. The game numbers them 0 to 5, 8 and 9. */
enum { WORLD_STAGES = 8 };
typedef struct {
    int number;
    const char *name;
    uint32_t overlay, overlay_rom;     /* file and where it starts */
    uint32_t resources;                /* file with the pickups' pictures */
    unsigned first, count;             /* its pickups in `places` */
} WorldStage;
extern const WorldStage world_stages[WORLD_STAGES];
const WorldStage *world_stage(int number); /* NULL for any other number */

typedef struct {
    int stage;
    uint32_t record; /* of the pickup */
    Reward stock;
    uint32_t needs;
} Place;
enum {
    PICKUPS = 84,
    TEMPLE_CHECK = PICKUPS, /* where the stock game gives the map */
    CLEARS = TEMPLE_CHECK + 1, CLEAR_COUNT = 7,
    PLACES = CLEARS, PLACES_WITH_CLEARS = CLEARS + CLEAR_COUNT
};
extern const Place places[PLACES_WITH_CLEARS];
/* The place that clearing a stage is, or -1 (Fortress ends the game). */
int clear_place(int stage);
/* "Wind 4", "Temple elevator", "Wind cleared". */
void place_name(unsigned place, char *text, unsigned size);
#ifdef __cplusplus
}
#endif
#endif
