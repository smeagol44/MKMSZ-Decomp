#ifndef AZ_FIGHTERS_H
#define AZ_FIGHTERS_H
#include "build.h"
#include "native.h"

typedef enum { STILL, JUMPING, BLOCKING, FOLLOWING, ATTACKING, BEHAVIORS } Behavior;
typedef enum { UNLIMITED, ORDINARY, RECHARGE, METERS } TrainingMeter;
typedef enum { HALF_RATE, FULL_RATE, DOUBLE_RATE, RATES } Rate;
typedef struct {
    uint8_t hero, enemy; /* native kinds, 4 and 18 are the two SOUL hosts */
    uint8_t behavior, enemy_health, player_health, energy, speed;
} Lesson;
static inline Lesson lesson_defaults(void)
{
    Lesson t = {SUB_ZERO, MONK, STILL, UNLIMITED, UNLIMITED, UNLIMITED, HALF_RATE};
    return t;
}

enum { ROOM_ITEMS = 8, ROOM_LEFT = -7987, ROOM_RIGHT = -7010, FIGHTER_PROCESSES = 130 };
typedef struct {
    Word records, manager[ROOM_ITEMS];
    unsigned occupied;
} RoomItems;
typedef struct {
    Word records;
    NativeBody body[2];
    CharacterCommand command[COMMANDS_MOST];
    unsigned commands;
    bool training, independent;
    Lesson start;
} Match;
typedef struct {
    Word controller, actor, generation;
    uint16_t pad, previous, pressed, health;
    unsigned choice, next;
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
    FighterBinding child[FIGHTER_PROCESSES]; /* covers both controller lists, including overflow */
    unsigned acting;
    Lesson lesson;
    unsigned last_hits, last_xp, last_step;
    RoomItems items;
    unsigned drops, since_ko;
    bool training;
} Fighters;

enum { FIGHTER_HOOKS = 18 };
Fighters *fighters(Machine *s);
const Fighters *training_state(const Stage *stage);
bool training_drop(Stage *stage, unsigned item);
unsigned fighter_hooks(ExtensionHook *out, bool training);
void fighters_open(Machine *s, const Match *match);
bool fighter_service(Machine *s, Word pc, const Match *match);
void fighter_step(Machine *s);
uint16_t fighter_pad(Machine *s, uint16_t now);
unsigned fighter_owner(Machine *s, Word process, ActKind kind);
void fighter_child(Machine *s, Word child);
bool act_rival(Machine *s);
void training_input(Stage *stage, uint16_t pad);
#endif
