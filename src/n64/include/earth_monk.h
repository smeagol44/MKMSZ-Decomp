#ifndef MKMSZ_EARTH_MONK_H
#define MKMSZ_EARTH_MONK_H

#include "action_calls.h"

extern void earth_run_flying_monk(void), earth_check_flying_monk_contact(void);
extern void earth_monk_burning_effect(void);
extern int actor_bottom_fixed(Actor *);

enum { MONK_FLIGHT_HEALTH = 0xA6 };

/* Clear the link in the previous child before passing the current controller
 * to its successor. Callers read next even when the clone result is ignored. */
#define MONK_START_REACTION(value) { \
    g_current_controller->arg0 = value; \
    if (g_current_controller->args[4]) \
        ((Controller *)g_current_controller->args[4])->args[5] = 0; \
    g_current_controller->args[5] = (u32)g_current_controller; \
    controller_clone_alloc(0x15, earth_monk_burning_effect); \
}

#endif
