#ifndef BYWARD_DEVICES_H
#define BYWARD_DEVICES_H
#include <SDL3/SDL.h>
#include <byward/clock.h>

/* Keyboard and gamepad events become a clock's timed actions. What a button
 * means is the game's table. */
/* A Binding's pad is an SDL_GamepadButton, or one of these. The triggers
 * act as buttons. */
enum { PAD_NONE = -1, PAD_LEFT_TRIGGER = SDL_GAMEPAD_BUTTON_COUNT, PAD_RIGHT_TRIGGER, PAD_INPUTS };
typedef struct {
    unsigned action;
    SDL_Scancode key; /* SDL_SCANCODE_UNKNOWN for none */
    int pad;
} Binding;
typedef struct {
    const Binding *button;
    size_t buttons;
    /* The left stick, in addition to whatever binds the directional pad. */
    unsigned left, right, up, down;
    unsigned stick; /* percent of its way at which it counts, 0 for half */
} Bindings;

typedef struct {
    const Bindings *map;
    SDL_Gamepad *pad; /* the first one found, or NULL */
    int axes[SDL_GAMEPAD_AXIS_COUNT];
    uint64_t origin; /* SDL time at which the session's clock starts */
} Devices;

void open_pad(Devices *d);
void close_pad(Devices *d);
/* Events of other kinds are ignored. False: the clock's queue is full. */
bool route_input(Devices *d, const SDL_Event *event, Clock *clock);
/* The key or pad input that an event presses, for assigning it. The kind is
 * KEYS or PAD, and the result PAD_NONE for any other event. The devices keep
 * track of the triggers. */
int pressed_input(Devices *d, const SDL_Event *event, Source *kind);
/* Vibration from 0 to 1 until the next call, or for at most a second. */
void shake_pad(Devices *d, float strength);

/* One binding table and timestamp queue per local player. The caller
 * advances all clocks at the same tick boundary. ID zero explicitly selects
 * keys. Losing a pad vacates its slot until the user reassigns it. */
typedef struct {
    Devices device;
    bool keyboard;
} LocalPlayer;
SDL_JoystickID local_id(const LocalPlayer *player);
bool local_assign(LocalPlayer *players, size_t count, size_t slot, SDL_JoystickID id, bool share, Clock *clock);
void local_clear(LocalPlayer *player, Clock *clock);
void local_leave(LocalPlayer *player, Clock *clock);
bool local_route(LocalPlayer *player, const SDL_Event *e, Clock *clock);
#endif
