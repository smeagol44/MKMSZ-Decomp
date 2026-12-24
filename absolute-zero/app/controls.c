#include "controls.h"
#include "replay.h"

static const Binding night[] = {
    {LEFTWARD, SDL_SCANCODE_LEFT, SDL_GAMEPAD_BUTTON_DPAD_LEFT},
    {RIGHTWARD, SDL_SCANCODE_RIGHT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT},
    {UPWARD, SDL_SCANCODE_UP, SDL_GAMEPAD_BUTTON_DPAD_UP},
    {DOWNWARD, SDL_SCANCODE_DOWN, SDL_GAMEPAD_BUTTON_DPAD_DOWN},
    {PULSE, SDL_SCANCODE_SPACE, SDL_GAMEPAD_BUTTON_SOUTH},
    {WARP, SDL_SCANCODE_X, SDL_GAMEPAD_BUTTON_WEST},
};
static const Binding game[] = {
    {LEFTWARD, SDL_SCANCODE_LEFT, SDL_GAMEPAD_BUTTON_DPAD_LEFT},
    {RIGHTWARD, SDL_SCANCODE_RIGHT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT},
    {UPWARD, SDL_SCANCODE_UP, SDL_GAMEPAD_BUTTON_DPAD_UP},
    {DOWNWARD, SDL_SCANCODE_DOWN, SDL_GAMEPAD_BUTTON_DPAD_DOWN},
    {INVENTORY_BUTTON, SDL_SCANCODE_I, SDL_GAMEPAD_BUTTON_BACK},
    {USE_BUTTON, SDL_SCANCODE_D, SDL_GAMEPAD_BUTTON_INVALID},
    {RESTART_BUTTON, SDL_SCANCODE_R, SDL_GAMEPAD_BUTTON_MISC1},
    {HIGH_PUNCH, SDL_SCANCODE_A, SDL_GAMEPAD_BUTTON_WEST},
    {LOW_PUNCH, SDL_SCANCODE_Z, SDL_GAMEPAD_BUTTON_SOUTH},
    {HIGH_KICK, SDL_SCANCODE_S, SDL_GAMEPAD_BUTTON_NORTH},
    {LOW_KICK, SDL_SCANCODE_X, SDL_GAMEPAD_BUTTON_EAST},
    {TURN_BUTTON, SDL_SCANCODE_C, SDL_GAMEPAD_BUTTON_INVALID},
    {RUN_BUTTON, SDL_SCANCODE_LSHIFT, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER},
    {BLOCK_BUTTON, SDL_SCANCODE_SPACE, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER},
};

const Bindings night_controls = {night, SDL_arraysize(night), LEFTWARD, RIGHTWARD, UPWARD, DOWNWARD, 0, 0};
const Bindings game_controls = {game,     SDL_arraysize(game), LEFTWARD,   RIGHTWARD, UPWARD,
                                DOWNWARD, TURN_BUTTON,         USE_BUTTON};

/* Use SDL's actual event queue without pumping live input into a replay. */
bool inject_replay(Clock *c, uint64_t origin)
{
    Devices scripted = {0};
    scripted.map = &night_controls;
    scripted.origin = origin;
    SDL_FlushEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST);
    for (size_t i = 0; i < REPLAY_COUNT; ++i) {
        Input in = replay[i];
        SDL_Event e = {0};
        e.common.timestamp = origin + in.ns;
        size_t b = 0;
        while (b < night_controls.buttons && night_controls.button[b].action != in.action) ++b;
        if (b == night_controls.buttons) return false;
        if (in.source == KEYS) {
            e.type = in.down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
            e.key.scancode = night_controls.button[b].key;
            e.key.down = in.down;
        } else {
            e.type = in.down ? SDL_EVENT_GAMEPAD_BUTTON_DOWN : SDL_EVENT_GAMEPAD_BUTTON_UP;
            e.gbutton.button = (Uint8)night_controls.button[b].pad;
            e.gbutton.down = in.down;
        }
        if (!SDL_PushEvent(&e) ||
            SDL_PeepEvents(&e, 1, SDL_GETEVENT, e.type, e.type) != 1 ||
            !route_input(&scripted, &e, c) || c->count != i + 1 ||
            c->queue[i].ns != in.ns || c->queue[i].action != in.action ||
            c->queue[i].source != in.source || c->queue[i].down != in.down)
            return false;
    }
    return true;
}
