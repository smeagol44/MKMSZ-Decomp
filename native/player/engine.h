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
typedef struct {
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
#endif
