#include "platform.h"
#include "replay.h"
#include <string.h>

static const unsigned caps[] = {30, 60, 90, 120, 144, 165, 240, 360, 0};

Settings defaults(void)
{
    Settings s = {120, true, true, false};
    return s;
}

unsigned next_cap(unsigned cap)
{
    for (size_t i = 0; i < SDL_arraysize(caps); ++i)
        if (cap == caps[i]) return caps[(i+1) % SDL_arraysize(caps)];
    return 120;
}

bool parse_cap(const char *text, unsigned *value)
{
    for (size_t i = 0; i < SDL_arraysize(caps); ++i) {
        char token[8];
        SDL_snprintf(token, sizeof token, "%u", caps[i]);
        if (!SDL_strcmp(token, text)) {
            *value = caps[i];
            return true;
        }
    }
    return false;
}

/* Versioned, fixed size. Reject truncated files and unknown fields. */
bool load_settings(const char *path, Settings *s)
{
    unsigned char bytes[9];
    SDL_IOStream *file = SDL_IOFromFile(path, "rb");
    if (!file) return false;
    size_t length = SDL_ReadIO(file, bytes, sizeof bytes);
    if (!SDL_CloseIO(file) || length != 8 || memcmp(bytes, "AUR1", 4) ||
        bytes[4] >= SDL_arraysize(caps) || bytes[5] > 1 || bytes[6] > 1 || bytes[7] > 1)
        return false;
    *s = (Settings){caps[bytes[4]], bytes[5] != 0, bytes[6] != 0, bytes[7] != 0};
    return true;
}

bool save_settings(const char *path, const Settings *s)
{
    unsigned char bytes[] = {'A','U','R','1',0,s->overlay,s->blend,s->fullscreen};
    while (bytes[4] < SDL_arraysize(caps) && caps[bytes[4]] != s->cap) ++bytes[4];
    if (bytes[4] == SDL_arraysize(caps)) return false;
    char *pending;
    if (SDL_asprintf(&pending, "%s.tmp", path) < 0) return false;
    bool ok = SDL_SaveFile(pending, bytes, sizeof bytes) && SDL_RenamePath(pending, path);
    if (!ok) SDL_RemovePath(pending);
    SDL_free(pending);
    return ok;
}

static const struct { unsigned action; SDL_Scancode key; SDL_GamepadButton pad; } bindings[] = {
    { LEFTWARD, SDL_SCANCODE_LEFT, SDL_GAMEPAD_BUTTON_DPAD_LEFT },
    { RIGHTWARD, SDL_SCANCODE_RIGHT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT },
    { UPWARD, SDL_SCANCODE_UP, SDL_GAMEPAD_BUTTON_DPAD_UP },
    { DOWNWARD, SDL_SCANCODE_DOWN, SDL_GAMEPAD_BUTTON_DPAD_DOWN },
    { PULSE, SDL_SCANCODE_SPACE, SDL_GAMEPAD_BUTTON_SOUTH },
    { WARP, SDL_SCANCODE_X, SDL_GAMEPAD_BUTTON_WEST },
    { INVENTORY_BUTTON, SDL_SCANCODE_I, SDL_GAMEPAD_BUTTON_BACK },
    { USE_BUTTON, SDL_SCANCODE_D, SDL_GAMEPAD_BUTTON_INVALID },
    { RESTART_BUTTON, SDL_SCANCODE_R, SDL_GAMEPAD_BUTTON_MISC1 },
    { HIGH_PUNCH, SDL_SCANCODE_A, SDL_GAMEPAD_BUTTON_WEST },
    { LOW_PUNCH, SDL_SCANCODE_Z, SDL_GAMEPAD_BUTTON_SOUTH },
    { HIGH_KICK, SDL_SCANCODE_S, SDL_GAMEPAD_BUTTON_NORTH },
    { LOW_KICK, SDL_SCANCODE_X, SDL_GAMEPAD_BUTTON_EAST },
    { TURN_BUTTON, SDL_SCANCODE_C, SDL_GAMEPAD_BUTTON_INVALID },
    { RUN_BUTTON, SDL_SCANCODE_LSHIFT, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER },
    { BLOCK_BUTTON, SDL_SCANCODE_SPACE, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER }
};

void open_pad(Devices *d)
{
    if (d->pad) return;
    int count;
    SDL_JoystickID *ids = SDL_GetGamepads(&count);
    for (int i = 0; ids && i < count && !d->pad; i++)
        d->pad = SDL_OpenGamepad(ids[i]);
    SDL_free(ids);
}

void close_pad(Devices *d)
{
    if (d->pad) SDL_CloseGamepad(d->pad);
    d->pad = NULL;
    SDL_zero(d->axes);
}

static bool axis(Devices *d, Simulation *s, uint64_t ns, int i, int value)
{
    if (i == SDL_GAMEPAD_AXIS_LEFT_TRIGGER || i == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) {
        if (!d->player) return true;
        /* Match the stick's hysteresis so small pressure changes don't retrigger. */
        bool down = value > (d->axes[i] ? 10000 : 16000);
        if (down == d->axes[i]) return true;
        d->axes[i] = down;
        unsigned action = i == SDL_GAMEPAD_AXIS_LEFT_TRIGGER ? TURN_BUTTON : USE_BUTTON;
        return sim_input(s, (Input){ns, PAD, action, down});
    }
    if (i != SDL_GAMEPAD_AXIS_LEFTX && i != SDL_GAMEPAD_AXIS_LEFTY) return true;
    int old = d->axes[i];
    int direction = value > 16000 ? 1 : value < -16000 ? -1 :
                    (value * old > 10000 ? old : 0);
    if (old == direction) return true;
    unsigned negative = i ? UPWARD : LEFTWARD, positive = i ? DOWNWARD : RIGHTWARD;
    d->axes[i] = direction;
    if (old && !sim_input(s, (Input){ns, STICK, old < 0 ? negative : positive, false}))
        return false;
    return !direction || sim_input(s, (Input){ns, STICK, direction < 0 ? negative : positive, true});
}

bool route_input(Devices *d, const SDL_Event *e, Simulation *s)
{
    uint64_t ns = e->common.timestamp > d->origin ? e->common.timestamp - d->origin : 0;
    SDL_JoystickID id = d->pad ? SDL_GetGamepadID(d->pad) : 0;
    if (e->type == SDL_EVENT_GAMEPAD_ADDED) {
        open_pad(d);
    } else if (e->type == SDL_EVENT_GAMEPAD_REMOVED && id == e->gdevice.which) {
        close_pad(d);
        open_pad(d);
        return sim_input(s, (Input){ns, PAD, 0, false}) && sim_input(s, (Input){ns, STICK, 0, false});
    } else if (e->type == SDL_EVENT_WINDOW_FOCUS_LOST) {
        SDL_zero(d->axes);
        for (int i = 0; i < SOURCES; ++i)
            if (!sim_input(s, (Input){ns, (Source)i, 0, false})) return false;
    } else if (e->type == SDL_EVENT_GAMEPAD_AXIS_MOTION && id == e->gaxis.which) {
        return axis(d, s, ns, e->gaxis.axis, e->gaxis.value);
    } else {
        bool key = e->type == SDL_EVENT_KEY_DOWN || e->type == SDL_EVENT_KEY_UP;
        bool pad = e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN || e->type == SDL_EVENT_GAMEPAD_BUTTON_UP;
        for (size_t i = 0; i < SDL_arraysize(bindings); ++i) {
            unsigned action = bindings[i].action;
            if (action > DOWNWARD && (action >= RUN_BUTTON) != d->player) continue;
            if (key && !e->key.repeat && e->key.scancode == bindings[i].key)
                return sim_input(s, (Input){ns, KEYS, bindings[i].action, e->key.down});
            if (pad && id == e->gbutton.which && e->gbutton.button == bindings[i].pad)
                return sim_input(s, (Input){ns, PAD, bindings[i].action, e->gbutton.down});
        }
    }
    return true;
}

/* Use SDL's actual event queue without pumping live input into a replay. */
bool inject_replay(Simulation *s, uint64_t origin)
{
    Devices scripted = {0};
    scripted.origin = origin;
    SDL_FlushEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST);
    for (size_t i = 0; i < REPLAY_COUNT; ++i) {
        Input in = replay[i];
        SDL_Event e = {0};
        e.common.timestamp = origin + in.ns;
        size_t b = 0;
        while (b < SDL_arraysize(bindings) && bindings[b].action != in.action) ++b;
        if (b == SDL_arraysize(bindings)) return false;
        if (in.source == KEYS) {
            e.type = in.down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
            e.key.scancode = bindings[b].key;
            e.key.down = in.down;
        } else {
            e.type = in.down ? SDL_EVENT_GAMEPAD_BUTTON_DOWN : SDL_EVENT_GAMEPAD_BUTTON_UP;
            e.gbutton.button = (Uint8)bindings[b].pad;
            e.gbutton.down = in.down;
        }
        if (!SDL_PushEvent(&e) ||
            SDL_PeepEvents(&e, 1, SDL_GETEVENT, e.type, e.type) != 1 ||
            !route_input(&scripted, &e, s) || s->count != i + 1 ||
            s->queue[i].ns != in.ns || s->queue[i].action != in.action ||
            s->queue[i].source != in.source || s->queue[i].down != in.down)
            return false;
    }
    return true;
}
