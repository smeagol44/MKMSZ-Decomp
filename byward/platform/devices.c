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

static bool axis(Devices *d, Clock *c, uint64_t ns, int i, int value)
{
    if (i == SDL_GAMEPAD_AXIS_LEFT_TRIGGER || i == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) {
        unsigned action = i == SDL_GAMEPAD_AXIS_LEFT_TRIGGER ? d->map->left_trigger : d->map->right_trigger;
        if (!action) return true;
        /* Match the stick's hysteresis so small pressure changes don't retrigger. */
        bool down = value > (d->axes[i] ? 10000 : 16000);
        if (down == d->axes[i]) return true;
        d->axes[i] = down;
        return clock_input(c, (Input){ns, PAD, action, down});
    }
    if (i != SDL_GAMEPAD_AXIS_LEFTX && i != SDL_GAMEPAD_AXIS_LEFTY) return true;
    int old = d->axes[i];
    int direction = value > 16000 ? 1 : value < -16000 ? -1 :
                    (value * old > 10000 ? old : 0);
    if (old == direction) return true;
    unsigned negative = i ? d->map->up : d->map->left, positive = i ? d->map->down : d->map->right;
    d->axes[i] = direction;
    if (old && !clock_input(c, (Input){ns, STICK, old < 0 ? negative : positive, false}))
        return false;
    return !direction || clock_input(c, (Input){ns, STICK, direction < 0 ? negative : positive, true});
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
