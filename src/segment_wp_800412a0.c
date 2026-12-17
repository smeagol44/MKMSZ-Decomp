#include "action_calls.h"
extern int func_80035260(Actor *a);
extern void func_80041094(void);

void func_800412A0(void)
{
    Actor *a = g_current_controller->actor;
    if (func_80035260(a)) {
        *(int *)((byte *)a + 0x2C) += (a->x < g_player_controller->actor->x) ? 0x2BC00 : -0x2BC00;
        g_current_controller->field68C = (Controller *)func_80041094;
    }
}
