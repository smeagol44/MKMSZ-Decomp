#include "action_calls.h"
extern void func_800546E8(void);

void func_8005ABD0(void)
{
    Actor *actor;

    actor = g_current_controller->actor;
    actor->y = g_current_controller->floor_y < 30000 ? g_current_controller->floor_y : actor->y;
    func_80030378(0x1E);
    animation_advance((byte *) actor);
    func_800546E8();
}
