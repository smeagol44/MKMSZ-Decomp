#include "actors.h"
extern void controller_wait(int ticks);
extern void actor_clear_motion(Actor *a);
int fighter_hang_or_land(Actor *a, int n)
{
    Controller *c;
    g_current_controller->airborne_ticks = 1;
    if (a->y < g_current_controller->floor_y && !g_current_controller->rope_attached) {
        n >>= 1;
        do {
            controller_wait(2);
            c = g_current_controller;
            n--;
        } while (a->y < c->floor_y && ((c->rope_attached == 0) & (n != 0)));
        if (n == 0 && a->y < c->floor_y) return 0x4000;
        c->airborne_ticks = 0;
        a->acceleration_y = 0;
        actor_clear_motion(a);
        a->y = g_current_controller->floor_y < 30000 ? g_current_controller->floor_y : a->y;
        return 0x8000;
    }
    g_current_controller->airborne_ticks = 0;
    a->acceleration_y = 0;
    actor_clear_motion(a);
    a->y = g_current_controller->floor_y < 30000 ? g_current_controller->floor_y : a->y;
    return 0x8000;
}
