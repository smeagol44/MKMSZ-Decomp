#include "action_calls.h"
extern int controller_opponent_side(Controller *);
extern void blood_fall_process(void), hit_blood_start(void);
void hit_spawn_blood(void)
{
    if (g_current_controller->actor->kind == 11) {
        g_current_controller->stream = (byte *)controller_opponent_side(g_current_controller);
        g_current_controller->args[6] = g_current_controller->actor->x;
        g_current_controller->args[7] = g_current_controller->actor->y + 0x1900;
        g_current_controller->arg0 = g_current_controller->actor->z;
        controller_clone_alloc(0x15, blood_fall_process);
    } else if (g_current_controller->actor->kind != 12) {
        g_current_controller->stream = (byte *)controller_opponent_side(g_current_controller);
        g_current_controller->args[6] = g_current_controller->actor->x;
        g_current_controller->args[7] = g_current_controller->actor->y;
        g_current_controller->arg0 = g_current_controller->actor->z;
        controller_clone_alloc(0x15, hit_blood_start);
    }
}
