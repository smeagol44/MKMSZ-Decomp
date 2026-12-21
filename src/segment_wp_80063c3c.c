#include "actors.h"
extern Controller *controller_find_masked(u16 type, u16 mask);
extern void controller_wait(int ticks);
extern void actor_cull_outside_view(Controller *c);
extern Controller *g_player_controller;

void cull_offscreen_enemies(void)
{
    Controller *c;
    for (;;) {
        controller_wait(1);
        if (g_player_controller == 0)
            continue;
        c = controller_find_masked(2, 0xFFFF);
        if (c)
            actor_cull_outside_view(c);
        c = controller_find_masked(3, 0xFFFF);
        if (c)
            actor_cull_outside_view(c);
        c = controller_find_masked(4, 0xFFFF);
        if (c)
            actor_cull_outside_view(c);
    }
}
