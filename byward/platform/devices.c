#include <byward/devices.h>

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

static bool bound(const Bindings *map, int pad, unsigned *action)
{
    for (size_t i = 0; i < map->buttons; ++i)
        if (map->button[i].pad == pad) {
            *action = map->button[i].action;
            return true;
        }
    return false;
}

static int trigger(int axis)
{
    return axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER ? PAD_LEFT_TRIGGER
           : axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER ? PAD_RIGHT_TRIGGER : PAD_NONE;
}

/* Hysteresis so that small pressure changes don't retrigger. */
static bool pulled(Devices *d, int i, int value, bool *down)
{
    *down = value > (d->axes[i] ? 10000 : 16000);
    if (*down == (d->axes[i] != 0)) return false;
    d->axes[i] = *down;
    return true;
}

static bool axis(Devices *d, Clock *c, uint64_t ns, int i, int value)
{
    if (trigger(i) != PAD_NONE) {
        bool down;
        unsigned action;
        return !pulled(d, i, value, &down) || !bound(d->map, trigger(i), &action) ||
               clock_input(c, (Input){ns, PAD, action, down});
    }
    if (i != SDL_GAMEPAD_AXIS_LEFTX && i != SDL_GAMEPAD_AXIS_LEFTY) return true;
    /* Released at five eighths of where it engages. */
    int on = (int)(d->map->stick ? d->map->stick : 50) * 320, off = on * 5 / 8;
    int old = d->axes[i];
    int direction = value > on ? 1 : value < -on ? -1 : (value * old > off ? old : 0);
    if (old == direction) return true;
    unsigned negative = i ? d->map->up : d->map->left, positive = i ? d->map->down : d->map->right;
    d->axes[i] = direction;
    if (old && !clock_input(c, (Input){ns, STICK, old < 0 ? negative : positive, false}))
        return false;
    return !direction || clock_input(c, (Input){ns, STICK, direction < 0 ? negative : positive, true});
}

int pressed_input(Devices *d, const SDL_Event *e, Source *kind)
{
    SDL_JoystickID id = d->pad ? SDL_GetGamepadID(d->pad) : 0;
    bool down;
    *kind = PAD;
    if (e->type == SDL_EVENT_KEY_DOWN && !e->key.repeat) {
        *kind = KEYS;
        return (int)e->key.scancode;
    }
    if (e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && id == e->gbutton.which) return e->gbutton.button;
    if (e->type == SDL_EVENT_GAMEPAD_AXIS_MOTION && id == e->gaxis.which && trigger(e->gaxis.axis) != PAD_NONE &&
        pulled(d, e->gaxis.axis, e->gaxis.value, &down) && down)
        return trigger(e->gaxis.axis);
    return PAD_NONE;
}

void shake_pad(Devices *d, float strength)
{
    if (!d->pad) return;
    Uint16 force = (Uint16)(SDL_clamp(strength, 0.0f, 1.0f) * 65535);
    /* Pads without motors refuse. That needs no report. */
    SDL_RumbleGamepad(d->pad, force, (Uint16)(force / 2), force ? 1000 : 0);
}

bool route_input(Devices *d, const SDL_Event *e, Clock *c)
{
    uint64_t ns = e->common.timestamp > d->origin ? e->common.timestamp - d->origin : 0;
    SDL_JoystickID id = d->pad ? SDL_GetGamepadID(d->pad) : 0;
    if (e->type == SDL_EVENT_GAMEPAD_ADDED) {
        open_pad(d);
    } else if (e->type == SDL_EVENT_GAMEPAD_REMOVED && id == e->gdevice.which) {
        close_pad(d);
        open_pad(d);
        return clock_input(c, (Input){ns, PAD, 0, false}) && clock_input(c, (Input){ns, STICK, 0, false});
    } else if (e->type == SDL_EVENT_WINDOW_FOCUS_LOST) {
        SDL_zero(d->axes);
        for (int i = 0; i < SOURCES; ++i)
            if (!clock_input(c, (Input){ns, (Source)i, 0, false})) return false;
    } else if (e->type == SDL_EVENT_GAMEPAD_AXIS_MOTION && id == e->gaxis.which) {
        return axis(d, c, ns, e->gaxis.axis, e->gaxis.value);
    } else {
        bool key = e->type == SDL_EVENT_KEY_DOWN || e->type == SDL_EVENT_KEY_UP;
        bool pad = e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN || e->type == SDL_EVENT_GAMEPAD_BUTTON_UP;
        for (size_t i = 0; i < d->map->buttons; ++i) {
            const Binding *b = &d->map->button[i];
            if (key && !e->key.repeat && e->key.scancode == b->key)
                return clock_input(c, (Input){ns, KEYS, b->action, e->key.down});
            if (pad && id == e->gbutton.which && e->gbutton.button == b->pad)
                return clock_input(c, (Input){ns, PAD, b->action, e->gbutton.down});
        }
    }
    return true;
}
