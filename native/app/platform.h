#ifndef AURORA_PLATFORM_H
#define AURORA_PLATFORM_H
#include <SDL3/SDL.h>
#include "simulation.h"

typedef struct {
    unsigned cap;                  /* 0 = uncapped */
    bool overlay, blend, fullscreen;
} Settings;

typedef struct {
    SDL_Gamepad *pad;
    int axes[SDL_GAMEPAD_AXIS_COUNT];
    uint64_t origin;
    bool player;
} Devices;

Settings defaults(void);
bool parse_cap(const char *text, unsigned *value);
unsigned next_cap(unsigned cap);
bool load_settings(const char *path, Settings *settings);
bool save_settings(const char *path, const Settings *settings);
void open_pad(Devices *d);
void close_pad(Devices *d);
bool route_input(Devices *d, const SDL_Event *event, Simulation *sim);
bool inject_replay(Simulation *sim, uint64_t origin);

#endif
