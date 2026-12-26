#ifndef AZ_FIGHTERS_H
#define AZ_FIGHTERS_H
#include "build.h"
#include "arena.h"
#include "native.h"

typedef enum { STILL, JUMPING, BLOCKING, FOLLOWING, ATTACKING, PLAYER_TWO, BEHAVIORS } Behavior;
typedef enum { UNLIMITED, ORDINARY, RECHARGE, METERS } TrainingMeter;
typedef enum { HALF_RATE, FULL_RATE, DOUBLE_RATE, RATES } Rate;
typedef struct {
    uint8_t hero, enemy; /* native kinds, 4 and 18 are the two SOUL hosts */
    uint8_t behavior, enemy_health, player_health, energy, speed, second_energy;
} Lesson;
/* Zero outside Training. Version 3 must reconstruct the original room. */
enum { TRAINING_V3 = 3, TRAINING_V4 = 4, TRAINING_V5 = 5, TRAINING_V7 = 7, TRAINING_NOW = 9 };
static inline Lesson lesson_start(unsigned revision)
{
    Lesson t = {SUB_ZERO, MONK, STILL, UNLIMITED, UNLIMITED, UNLIMITED,
                (uint8_t)(revision == TRAINING_V3 ? HALF_RATE : FULL_RATE), UNLIMITED};
    return t;
}

static inline Lesson lesson_defaults(void) { return lesson_start(TRAINING_NOW); }

enum { ROOM_ITEMS = 8, ROOM_LEFT = -7987, FIGHTER_PROCESSES = 130 };
static inline int room_right(unsigned revision)
{
    /* Leave a margin before the doorway at -5739. */
    return revision == TRAINING_V3 ? -7010 : -6000;
}
typedef struct {
    Word records, manager[ROOM_ITEMS];
    unsigned occupied;
} RoomItems;
typedef struct {
    Word records;
    NativeBody body[2];
    CharacterCommand command[COMMANDS_MOST];
    unsigned commands;
    Word input[12], release, walk[2][2];
    uint8_t training;
    bool independent, imported_enemy;
    Lesson start;
} Match;
typedef struct {
    Word controller, actor, generation, reaction, slide;
    uint16_t pad, previous, pressed, health;
    unsigned choice, next;
    unsigned life, energy, impact;
    unsigned hits, xp, display;
    /* A separate local input stream can drive the opponent instead of a policy. */
    bool scripted;
    uint8_t direction[TOKENS_IN_COMMAND];
    Word when[TOKENS_IN_COMMAND];
    unsigned pending; /* move index plus one, only on this tick */
    ActNotes notes;
} Fighter;
typedef struct {
    Word process, generation;
    unsigned side;
} FighterBinding;
typedef struct {
    Fighter fighter[2];
    Duel duel;
    FighterBinding child[FIGHTER_PROCESSES]; /* covers both controller lists, including overflow */
    unsigned acting;
    Lesson lesson;
    unsigned last_hits, last_xp, last_step;
    RoomItems items;
    unsigned drops, since_ko;
    bool settling;
    uint16_t second;
    uint8_t training;
} Fighters;

enum { FIGHTER_HOOKS = 152 };
Fighters *fighters(Machine *s);
const Fighters *training_state(const Stage *stage);
bool training_drop(Stage *stage, unsigned item);
unsigned fighter_hooks(ExtensionHook *out, const Match *match);
unsigned fighter_command(Machine *s, const Fighter *f, unsigned count);
void fighters_open(Machine *s, const Match *match);
bool fighter_service(Machine *s, Word pc, const Match *match);
void fighter_step(Machine *s);
bool fighter_arena(Stage *stage, const Duel *start);
bool fighter_drop(Stage *stage, unsigned pickup);
bool fighter_contest(Stage *stage, const uint16_t buttons[2]);
uint16_t fighter_pad(Machine *s, uint16_t now);
unsigned fighter_owner(Machine *s, Word process, ActKind kind);
void fighter_child(Machine *s, Word child);
bool act_rival(Machine *s);
void training_input(Stage *stage, uint16_t pad);
#endif
