#include "action_calls.h"
extern int random_spread(int limit);
extern int sfx_pan_at_fixed_x(int);
extern void effect_create_actor(int, byte *, int, int, int, int);
extern byte *pickup_resources;
extern int D_802F2204;

void bridge_spawn_hit_fragment(void)
{
    int x;
    g_current_controller->actor = 0;
    gameplay_sfx_wrapper(0x145, 0, (signed char)sfx_pan_at_fixed_x(player_actor->x));
    effect_create_actor(3, pickup_resources + 0x42D0, player_actor->x + ((player_actor->render & 0x10) ? -0x1E00 : 0x1E00),
                  D_802F2204 - 0x6C00, 0, 0);
    if (!g_current_controller->actor)
        controller_exit_current();
    g_current_controller->actor->velocity_x = random_spread(0x12000);
    g_current_controller->actor->velocity_y = -0x32000;
    controller_wait(4);
    controller_exit_current();
}
