#include "action_calls.h"
extern void effect_blood_unlimited(void);

void bridge_start_front_effect(void)
{
    Controller *c = g_current_controller;
    int x;
    c->stream = (byte *)g_player_controller->args[6];
    x = player_actor->x;
    if (player_actor->render & 0x10)
        x -= 0x1E00;
    else
        x += 0x1E00;
    c->args[6] = x;
    g_current_controller->arg0 = player_actor->z;
    g_current_controller->arg1 = 0;
    g_current_controller->args[0] = 0;
    controller_clone_alloc(0x15, effect_blood_unlimited);
    controller_exit_current();
}
