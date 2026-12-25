#ifndef AZ_PLAN_H
#define AZ_PLAN_H
/* Everything that a seed decides, before any of it touches the game. The
 * draws are those of the MKMSZ-Randomizer, so that a seed with the same
 * options gives the same run there and here. Nothing in it uses the game's
 * own random numbers. */
#include "powers.h"
#include "world.h"

enum { SEED_LENGTH = 16, ENEMY_RECORDS = 104, REQUIRED_STOCK = -1, REQUIRED_BY_SEED = 10 };
typedef struct {
    char seed[SEED_LENGTH + 1]; /* 16 uppercase hexadecimal digits */
    /* Placement */
    bool powers;         /* powers are nine pickups instead of experience */
    bool clears;         /* clearing a stage is a check, too */
    bool beatable;       /* accept seeds where a few checks stay out of reach */
    int required;        /* powers for the end: REQUIRED_STOCK, 0 to 9, or REQUIRED_BY_SEED */
    bool shuffle_powers; /* the order in which powers come */
    bool enemies;
    /* A multiworld's server has placed everything, so no seed is drawn from
     * for that: what lies where, the order of the powers, and whether each of
     * them is an item of its own. */
    bool network, single;
    uint8_t at[PLACES_WITH_CLEARS], order[POWERS];
} PlanOptions;

typedef struct {
    uint32_t record; /* of its type, in the clean image */
    uint8_t stage, stock;
    bool fixed;
} EnemyRecord;
extern const EnemyRecord enemy_records[ENEMY_RECORDS];
typedef enum { WATER_STOCK, WATER_HULK, WATER_FAST, WATER_15, WATER_16, WATER_17, WATER_14_16 } WaterEnemies;

typedef struct {
    unsigned count;                      /* places in play: PLACES or PLACES_WITH_CLEARS */
    Reward at[PLACES_WITH_CLEARS];
    uint8_t sphere[PLACES_WITH_CLEARS];  /* step at which it can be reached first, 0: never */
    unsigned spheres;
    uint32_t attempt;
    int required_powers;                 /* -1: the stock experience check */
    int required_xp;
    uint8_t order[POWERS];               /* tier -> stock power */
    uint8_t enemy[ENEMY_RECORDS];        /* type */
    WaterEnemies water;
    bool fast_prison;
    bool powers, network, single;        /* as in the options */
} Plan;

extern const char *const power_names[POWERS];
/* Experience at which each power comes in the stock game. */
extern const int power_xp[POWERS];
bool plan_make(const PlanOptions *options, Plan *plan);
/* Any text becomes a seed; 16 hexadecimal digits stay what they are. */
void seed_from_text(const char *text, char seed[SEED_LENGTH + 1]);
/* A readable list of the run, for whoever wants to be spoiled. Returns the
 * length that it needs. */
unsigned plan_describe(const PlanOptions *options, const Plan *plan, char *text, unsigned size);
#endif
