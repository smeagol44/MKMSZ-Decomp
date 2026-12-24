#ifndef BYWARD_DEVICES_H
#define BYWARD_DEVICES_H
#include <SDL3/SDL.h>
#include <byward/clock.h>

/* Keyboard and gamepad events become a clock's timed actions. What a button
 * means is the game's table. */
typedef struct {
    unsigned action;
    SDL_Scancode key;
    SDL_GamepadButton pad;
} Binding;
typedef struct {
    const Binding *button;
    size_t buttons;
    /* The left stick, in addition to whatever binds the directional pad. */
    unsigned left, right, up, down;
    unsigned left_trigger, right_trigger; /* zero: unused */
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
#endif
