#ifndef AURORA_PLATFORM_H
#define AURORA_PLATFORM_H
#include <SDL3/SDL.h>
#include "simulation.h"
#include "settings.h"

typedef struct {
    SDL_Gamepad *pad;
    int axes[SDL_GAMEPAD_AXIS_COUNT];
    uint64_t origin;
    bool player;
} Devices;

void open_pad(Devices *d);
void close_pad(Devices *d);
bool route_input(Devices *d, const SDL_Event *event, Simulation *sim);
bool inject_replay(Simulation *sim, uint64_t origin);

#endif
