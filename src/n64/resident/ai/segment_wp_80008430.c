#include "actors.h"
extern void actor_clear_motion(Actor *a);
extern void fighter_loop_idle(void);
extern int animation_advance(Actor *a);
void enemy_resume_idle(void)
{
    actor_clear_motion(g_current_controller->actor);
    g_current_controller->args[3] = (u32)g_current_controller->stream;
    fighter_loop_idle();
    animation_advance(g_current_controller->actor);
    g_current_controller->stream -= 4;
    while (*(u32 *)g_current_controller->stream == 8)
        g_current_controller->stream += 20;
    g_current_controller->args[2] = (u32)g_current_controller->stream + 4;
    while (*(u32 *)(g_current_controller->args[2] - 4) != 1)
        g_current_controller->args[2] += 4;
    g_current_controller->args[2] -= 8;
    if (g_current_controller->args[3] >= (u32)g_current_controller->stream
        && g_current_controller->args[3] <= g_current_controller->args[2])
        g_current_controller->stream = (byte *)g_current_controller->args[3];
}
