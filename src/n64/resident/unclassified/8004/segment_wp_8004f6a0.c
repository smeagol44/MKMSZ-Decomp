#include "action_calls.h"
extern int random_uniform(int), random_spread(int);
extern void effect_blood_unlimited(void);
typedef struct { byte pad[0x44]; int frame_index; } Record44;
extern Record44 *prison_bridge_boss_pose;

void blood_burst_from_back(void)
{
    Actor *actor = g_current_controller->actor;
    short count = g_current_controller->arg0;
    short delay = (int)g_current_controller->arg1;
    while (count > 0) {
        g_current_controller->stream = (byte *)(actor->render & 0x10 ? 0x4000 : 0x8000);
        g_current_controller->args[6] = actor->x + (actor->render & 0x10 ? -0xA00 : 0xA00);
        g_current_controller->args[7] = actor->y;
        g_current_controller->arg0 = actor->z;
        g_current_controller->arg1 = (struct Pickup *)(random_uniform(7) << 16);
        g_current_controller->args[0] = random_spread(5) << 16;
        controller_clone_alloc(0x15, effect_blood_unlimited);
        if (delay) {
            if (prison_bridge_boss_pose->frame_index == 0x13)
                break;
            if (g_player_controller->action == 0x502)
                break;
            count++;
            controller_wait((u16)delay);
        }
        count--;
    }
    controller_exit_current();
}
