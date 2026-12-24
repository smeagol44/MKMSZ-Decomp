#ifndef AZ_CONTROLS_H
#define AZ_CONTROLS_H
#include "session.h"
#include <byward/devices.h>

extern const Bindings game_controls, night_controls;
/* Feed Night Signal's script through SDL's event queue. */
bool inject_replay(Clock *clock, uint64_t origin);
#endif
