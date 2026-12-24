#ifndef AZ_PLAYER_H
#define AZ_PLAYER_H
#include "media.h"
#include <byward/coroutine.h>

enum {
    KEY_TURN = 1, KEY_RUN = 4, KEY_BLOCK = 8, KEY_HP = 16, KEY_LP = 32,
    KEY_HK = 64, KEY_LK = 128, KEY_UP = 0x1000, KEY_RIGHT = 0x2000,
    KEY_DOWN = 0x4000, KEY_LEFT = 0x8000
};
typedef struct {
    uint16_t buttons, pressed;
} PlayerInput;
enum { ROUND_HP = 100 };
typedef struct {
    int x, y, dx, dy, width, height;
    uint32_t image;
    uint16_t action, wait;
    bool flipped, vertical;
} OpponentPose;
typedef struct {
    OpponentPose opponent;
    uint32_t round, hits[2], guards[2], wins[2], switches, retirements;
    uint16_t xp, tier, chain;
    uint16_t hp[2], impact[2], round_delay, processes, references;
    bool guarded[2];
    uint32_t tick, digest, image, cursor, calls, hits_tested, sounds, contacts;
    int x, y, vx, vy, dx, dy, width, height;
    uint16_t action, buttons, period, timer, wait, request;
    bool flipped, vertical;
} PlayerPose;

/* The caller owns the host stack that this runs on and the input. Respond
 * once per tick. Returning false ends the process. */
typedef bool (*Exchange)(void *context, const PlayerPose *pose, PlayerInput *next);
typedef void (*Visit)(void *context, uint32_t address, const char *name, unsigned count);
const char *player_run(FighterMedia *media, Exchange exchange, Visit report, void *context);

/* Two fighters, each on a coroutine of its own. A check can supply another
 * way to open one, or NULL here for the engine's. */
typedef Coroutine *(*OpenStack)(void (*entry)(void *), void *argument);
const char *encounter_run(FighterMedia *, Exchange, Visit, void *);
#endif
