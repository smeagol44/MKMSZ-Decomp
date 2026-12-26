#ifndef AZ_CONTROLS_H
#define AZ_CONTROLS_H
#include "session.h"
#include <byward/devices.h>

/* What the player can assign, in the order of the menu. */
typedef enum {
    BIND_LEFT, BIND_RIGHT, BIND_UP, BIND_DOWN, BIND_RUN, BIND_TURN, BIND_BLOCK,
    BIND_HIGH_PUNCH, BIND_LOW_PUNCH, BIND_HIGH_KICK, BIND_LOW_KICK, BIND_USE, BIND_INVENTORY, BIND_REPLAY, BIND_RESET,
    BIND_COUNT
} Bind;
/* One key and one button of the pad for each, PAD_NONE or
 * SDL_SCANCODE_UNKNOWN if it has none. */
typedef struct {
    SDL_Scancode key[BIND_COUNT];
    int pad[BIND_COUNT];
} Controls;

extern const Bindings game_controls, night_controls;
Controls standard_controls(void);
const char *bind_label(Bind which);
const char *bind_key(Bind which);   /* the name in the settings file */
/* Names on screen. pad may be NULL. */
void bind_name(const Controls *c, Bind which, bool on_pad, SDL_Gamepad *pad, char *text, size_t size);
/* False for the few that the application keeps, and for no key or button. */
bool bind_allowed(bool on_pad, int code);
/* A pad input in the settings file, "none" for none, and back. */
const char *pad_token(int code);
int pad_code(const char *token);
/* Assign a key or a button. Whatever else had it takes the old one, so
 * nothing can be lost. False if it is not allowed. */
bool bind_set(Controls *c, Bind which, bool on_pad, int code);

/* The player's own table for route_input. */
typedef struct {
    Binding button[BIND_COUNT + 1];
    Bindings map;
} ControlMap;
void control_map(ControlMap *m, const Controls *c, unsigned stick_percent);
/* Feed Night Signal's script through SDL's event queue. */
bool inject_replay(Clock *clock, uint64_t origin);
#endif
