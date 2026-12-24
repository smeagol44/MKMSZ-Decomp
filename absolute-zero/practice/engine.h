#ifndef AURORA_ENGINE_H
#define AURORA_ENGINE_H
#include "media.h"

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

/* The caller owns the host thread and input. The engine owns the suspended
 * C stack. Respond once per tick. Returning false terminates the process. */
typedef bool (*Exchange)(void *context, const PlayerPose *pose, PlayerInput *next);
typedef void (*Visit)(void *context, uint32_t address, const char *name, unsigned count);
const char *player_run(FighterMedia *media, Exchange exchange, Visit report, void *context);

/* A sleeping stack is resumed by one dispatcher only. destroy() must
 * wake a suspended entry and join it before returning. */
typedef struct {
    void *(*start)(void (*entry)(void *), void *arg);
    void (*resume)(void *stack);
    void (*yield)(void *stack);
    void (*destroy)(void *stack);
} StackOps;
const char *encounter_run(FighterMedia *, const StackOps *, Exchange, Visit, void *);
#endif
