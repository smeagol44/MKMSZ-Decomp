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
static const struct {
    const char *key, *label;
    Binding standard;
} binds[BIND_COUNT] = {
    [BIND_LEFT] = {"left", "Move left", {LEFTWARD, SDL_SCANCODE_LEFT, SDL_GAMEPAD_BUTTON_DPAD_LEFT}},
    [BIND_RIGHT] = {"right", "Move right", {RIGHTWARD, SDL_SCANCODE_RIGHT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT}},
    [BIND_UP] = {"up", "Jump, climb", {UPWARD, SDL_SCANCODE_UP, SDL_GAMEPAD_BUTTON_DPAD_UP}},
    [BIND_DOWN] = {"down", "Crouch", {DOWNWARD, SDL_SCANCODE_DOWN, SDL_GAMEPAD_BUTTON_DPAD_DOWN}},
    [BIND_RUN] = {"run", "Run", {RUN_BUTTON, SDL_SCANCODE_LSHIFT, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER}},
    [BIND_TURN] = {"turn", "Turn around", {TURN_BUTTON, SDL_SCANCODE_C, PAD_LEFT_TRIGGER}},
    [BIND_BLOCK] = {"block", "Block", {BLOCK_BUTTON, SDL_SCANCODE_SPACE, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER}},
    [BIND_HIGH_PUNCH] = {"high_punch", "High punch", {HIGH_PUNCH, SDL_SCANCODE_A, SDL_GAMEPAD_BUTTON_WEST}},
    [BIND_LOW_PUNCH] = {"low_punch", "Low punch", {LOW_PUNCH, SDL_SCANCODE_Z, SDL_GAMEPAD_BUTTON_SOUTH}},
    [BIND_HIGH_KICK] = {"high_kick", "High kick", {HIGH_KICK, SDL_SCANCODE_S, SDL_GAMEPAD_BUTTON_NORTH}},
    [BIND_LOW_KICK] = {"low_kick", "Low kick", {LOW_KICK, SDL_SCANCODE_X, SDL_GAMEPAD_BUTTON_EAST}},
    [BIND_USE] = {"use", "Use item, confirm", {USE_BUTTON, SDL_SCANCODE_D, PAD_RIGHT_TRIGGER}},
    [BIND_RESET] = {"quick_reset", "Quick Reset", {QUICK_RESET_BUTTON, SDL_SCANCODE_R, SDL_GAMEPAD_BUTTON_LEFT_STICK}},
    [BIND_REPLAY] = {"save_replay", "Save Replay", {SAVE_REPLAY_BUTTON, SDL_SCANCODE_F6, SDL_GAMEPAD_BUTTON_RIGHT_STICK}},
    [BIND_INVENTORY] = {"inventory", "Inventory", {INVENTORY_BUTTON, SDL_SCANCODE_I, SDL_GAMEPAD_BUTTON_BACK}},
};

/* The standard table with the restart keys, which only launches from a
 * command line have. */
static const Binding game[] = {
    {LEFTWARD, SDL_SCANCODE_LEFT, SDL_GAMEPAD_BUTTON_DPAD_LEFT},
    {RIGHTWARD, SDL_SCANCODE_RIGHT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT},
    {UPWARD, SDL_SCANCODE_UP, SDL_GAMEPAD_BUTTON_DPAD_UP},
    {DOWNWARD, SDL_SCANCODE_DOWN, SDL_GAMEPAD_BUTTON_DPAD_DOWN},
    {INVENTORY_BUTTON, SDL_SCANCODE_I, SDL_GAMEPAD_BUTTON_BACK},
    {USE_BUTTON, SDL_SCANCODE_D, PAD_RIGHT_TRIGGER},
    {RESTART_BUTTON, SDL_SCANCODE_R, SDL_GAMEPAD_BUTTON_MISC1},
    {HIGH_PUNCH, SDL_SCANCODE_A, SDL_GAMEPAD_BUTTON_WEST},
    {LOW_PUNCH, SDL_SCANCODE_Z, SDL_GAMEPAD_BUTTON_SOUTH},
    {HIGH_KICK, SDL_SCANCODE_S, SDL_GAMEPAD_BUTTON_NORTH},
    {LOW_KICK, SDL_SCANCODE_X, SDL_GAMEPAD_BUTTON_EAST},
    {TURN_BUTTON, SDL_SCANCODE_C, PAD_LEFT_TRIGGER},
    {RUN_BUTTON, SDL_SCANCODE_LSHIFT, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER},
    {BLOCK_BUTTON, SDL_SCANCODE_SPACE, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER},
};

const Bindings night_controls = {night, SDL_arraysize(night), LEFTWARD, RIGHTWARD, UPWARD, DOWNWARD, 0};
const Bindings game_controls = {game, SDL_arraysize(game), LEFTWARD, RIGHTWARD, UPWARD, DOWNWARD, 0};

Controls standard_controls(void)
{
    Controls c;
    for (int i = 0; i < BIND_COUNT; ++i) {
        c.key[i] = binds[i].standard.key;
        c.pad[i] = binds[i].standard.pad;
    }
    return c;
}

const char *bind_label(Bind which) { return binds[which].label; }
const char *bind_key(Bind which) { return binds[which].key; }

static const char *face(SDL_GamepadButtonLabel label)
{
    switch (label) {
    case SDL_GAMEPAD_BUTTON_LABEL_A: return "A";
    case SDL_GAMEPAD_BUTTON_LABEL_B: return "B";
    case SDL_GAMEPAD_BUTTON_LABEL_X: return "X";
    case SDL_GAMEPAD_BUTTON_LABEL_Y: return "Y";
    case SDL_GAMEPAD_BUTTON_LABEL_CROSS: return "Cross";
    case SDL_GAMEPAD_BUTTON_LABEL_CIRCLE: return "Circle";
    case SDL_GAMEPAD_BUTTON_LABEL_SQUARE: return "Square";
    case SDL_GAMEPAD_BUTTON_LABEL_TRIANGLE: return "Triangle";
    default: return NULL;
    }
}

static const char *pad_name(int code, SDL_Gamepad *pad)
{
    static const char *const names[] = {
        [SDL_GAMEPAD_BUTTON_SOUTH] = "A", [SDL_GAMEPAD_BUTTON_EAST] = "B", [SDL_GAMEPAD_BUTTON_WEST] = "X",
        [SDL_GAMEPAD_BUTTON_NORTH] = "Y", [SDL_GAMEPAD_BUTTON_BACK] = "Back", [SDL_GAMEPAD_BUTTON_GUIDE] = "Guide",
        [SDL_GAMEPAD_BUTTON_START] = "Start", [SDL_GAMEPAD_BUTTON_LEFT_STICK] = "Left stick press",
        [SDL_GAMEPAD_BUTTON_RIGHT_STICK] = "Right stick press", [SDL_GAMEPAD_BUTTON_LEFT_SHOULDER] = "LB",
        [SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER] = "RB", [SDL_GAMEPAD_BUTTON_DPAD_UP] = "D-pad up",
        [SDL_GAMEPAD_BUTTON_DPAD_DOWN] = "D-pad down", [SDL_GAMEPAD_BUTTON_DPAD_LEFT] = "D-pad left",
        [SDL_GAMEPAD_BUTTON_DPAD_RIGHT] = "D-pad right", [SDL_GAMEPAD_BUTTON_MISC1] = "Share",
        [SDL_GAMEPAD_BUTTON_RIGHT_PADDLE1] = "R4", [SDL_GAMEPAD_BUTTON_LEFT_PADDLE1] = "L4",
        [SDL_GAMEPAD_BUTTON_RIGHT_PADDLE2] = "R5", [SDL_GAMEPAD_BUTTON_LEFT_PADDLE2] = "L5",
        [SDL_GAMEPAD_BUTTON_TOUCHPAD] = "Touchpad"};
    if (code == PAD_LEFT_TRIGGER) return "LT";
    if (code == PAD_RIGHT_TRIGGER) return "RT";
    if (code < 0) return "None";
    const char *own = pad ? face(SDL_GetGamepadButtonLabel(pad, (SDL_GamepadButton)code)) : NULL;
    if (own) return own;
    return (size_t)code < SDL_arraysize(names) && names[code] ? names[code] : "Extra button";
}

void bind_name(const Controls *c, Bind which, bool on_pad, SDL_Gamepad *pad, char *text, size_t size)
{
    const SDL_Scancode key = c->key[which];
    /* What is printed on the key in this keyboard's layout. */
    const char *name = on_pad ? pad_name(c->pad[which], pad)
                       : key ? SDL_GetKeyName(SDL_GetKeyFromScancode(key, SDL_KMOD_NONE, false)) : "None";
    if (!*name) name = SDL_GetScancodeName(key);
    SDL_strlcpy(text, name, size);
}

const char *pad_token(int code)
{
    if (code == PAD_LEFT_TRIGGER) return "lefttrigger";
    if (code == PAD_RIGHT_TRIGGER) return "righttrigger";
    const char *name = code < 0 ? NULL : SDL_GetGamepadStringForButton((SDL_GamepadButton)code);
    return name ? name : "none";
}

int pad_code(const char *token)
{
    if (!SDL_strcmp(token, "lefttrigger")) return PAD_LEFT_TRIGGER;
    if (!SDL_strcmp(token, "righttrigger")) return PAD_RIGHT_TRIGGER;
    return SDL_GetGamepadButtonFromString(token); /* PAD_NONE if unknown */
}

bool bind_allowed(bool on_pad, int code)
{
    if (on_pad) return code >= 0 && code < PAD_INPUTS && code != SDL_GAMEPAD_BUTTON_START && code != SDL_GAMEPAD_BUTTON_GUIDE;
    return code > SDL_SCANCODE_UNKNOWN && code < SDL_SCANCODE_COUNT && code != SDL_SCANCODE_ESCAPE &&
           (code < SDL_SCANCODE_F1 || code > SDL_SCANCODE_F3) && code != SDL_SCANCODE_F11 &&
           *SDL_GetScancodeName((SDL_Scancode)code);
}

bool bind_set(Controls *c, Bind which, bool on_pad, int code)
{
    if (!bind_allowed(on_pad, code)) return false;
    for (int i = 0; i < BIND_COUNT; ++i) {
        if (on_pad && c->pad[i] == code) c->pad[i] = c->pad[which];
        if (!on_pad && c->key[i] == (SDL_Scancode)code) c->key[i] = c->key[which];
    }
    if (on_pad) c->pad[which] = code;
    else c->key[which] = (SDL_Scancode)code;
    return true;
}

void control_map(ControlMap *m, const Controls *c, unsigned stick_percent)
{
    for (int i = 0; i < BIND_COUNT; ++i) m->button[i] = (Binding){binds[i].standard.action, c->key[i], c->pad[i]};
    /* Only the fixed command-line map has one-touch restart. R and the
     * pad's Share button are ordinary assignable controls in the app. */
    m->map = (Bindings){m->button, BIND_COUNT, LEFTWARD, RIGHTWARD, UPWARD, DOWNWARD, stick_percent};
}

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
