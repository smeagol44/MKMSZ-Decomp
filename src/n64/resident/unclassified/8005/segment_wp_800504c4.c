#include "action_calls.h"
extern int controller_opponent_side(Controller *);
extern void func_80062010(void), hit_blood_start(void);
void hit_spawn_blood(void)
{
    if (g_current_controller->actor->field78 == 11) {
        g_current_controller->stream = (byte *)controller_opponent_side(g_current_controller);
        g_current_controller->args[6] = g_current_controller->actor->x;
        g_current_controller->args[7] = g_current_controller->actor->y + 0x1900;
        g_current_controller->arg0 = g_current_controller->actor->z;
        controller_clone_alloc(0x15, func_80062010);
    } else if (g_current_controller->actor->field78 != 12) {
        g_current_controller->stream = (byte *)controller_opponent_side(g_current_controller);
        g_current_controller->args[6] = g_current_controller->actor->x;
        g_current_controller->args[7] = g_current_controller->actor->y;
        g_current_controller->arg0 = g_current_controller->actor->z;
        controller_clone_alloc(0x15, hit_blood_start);
    }
}
