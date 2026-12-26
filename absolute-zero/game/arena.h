#ifndef AZ_ARENA_H
#define AZ_ARENA_H
#include "environment.h"
#include <stdint.h>

/* Fixed order in simulation 6. Store only choices, never a native struct. */
typedef enum {
    V_ARENA, V_MODE, V_TARGET, V_LIVES, V_TIMER, V_HEALTH, V_DAMAGE,
    V_ENERGY, V_TRAPS, V_FALL, V_DROPS, V_POOL, V_KIT, V_RATE, V_IMPACT, V_COUNT
} Rule;
enum { VS_MONASTERY, VS_GARDENS, VS_FOUNDRY, VS_ARENAS };
enum { VS_SETS, VS_STOCKS, VS_TIMED };
enum { VS_READY, VS_FIGHT, VS_BREAK_TIME, VS_FINISHED };
enum { VS_RESTORE = 1, VS_REFILL, VS_ARMOR, VS_FURY, VS_PICKUPS = 4, VS_BELT = 3 };
enum { ARENA_REVISION = 10, ARENA_X = -7000, VS_TRAPS = 3, VS_DECKS = 3, VS_SECOND = 30 };
typedef struct { uint8_t value[V_COUNT]; } Ruleset;
typedef struct { int left, right, y; } Platform;
typedef struct {
    const char *name, *description;
    int extent, spawn, decks, traps;
    Platform floor[VS_DECKS];
    int hammer[VS_TRAPS];
} Arena;
typedef struct {
    unsigned item[VS_BELT], count, slot, armor, fury, grace, flash;
} Belt;
typedef struct {
    Environment env;
    Ruleset rules;
    unsigned round, score[2], remaining, phase, wait, winner, result, ko, elapsed;
    unsigned moving, trap[VS_TRAPS], near[2], fall, pickup, sequence, next;
    int drop_x, drop_y;
    unsigned hp[2], mana[2], full[2];
    uint16_t buttons[2], ignore[2];
    Belt bag[2];
} Duel;

#ifdef __cplusplus
extern "C" {
#endif
extern const Arena arenas[VS_ARENAS], stages[VS_ARENAS];
const Arena *duel_layout(const Duel *d);
void duel_terrain(Duel *d, const Body body[2], Contacts *out);
extern const char *const pickup_name[VS_PICKUPS + 1];
Ruleset rules_default(void);
unsigned rule_limit(Rule key);
bool rule_valid(const Ruleset *r);
bool rule_visible(const Ruleset *r, Rule key);
void rule_change(Ruleset *r, Rule key, int delta);
void duel_begin(Duel *d, Ruleset rules, bool modern);
void duel_next(Duel *d);
void duel_score(Duel *d, unsigned ko);
void duel_items(Duel *d, const int x[2], const int y[2], const uint16_t pad[2]);
void duel_environment(Duel *d, const int x[2], const int y[2], const uint16_t pad[2]);
unsigned duel_damage(const Duel *d, unsigned victim, unsigned damage);
uint32_t duel_digest(uint32_t h, const Duel *d);
#ifdef __cplusplus
}
#endif
#endif
