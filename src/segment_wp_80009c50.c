#include "actors.h"
extern void controller_wait(int);
extern Controller *find_projectile_controller(void);

void func_80009C50(void)
{
    Controller *other;
    Actor *actor;
    do {
        controller_wait(1);
        other = find_projectile_controller();
        if (!other) return;
        actor = other->actor;
        g_current_controller->arg0 = (int)other->input;
        g_current_controller->args[1] = actor->x >> 8;
        g_current_controller->args[0] = ((u16 *)g_current_controller->arg0)[0];
        g_current_controller->args[2] = ((u16 *)g_current_controller->arg0)[2] * 3;
        if (actor->render & 0x10) {
            g_current_controller->args[0] = -g_current_controller->args[0];
            g_current_controller->args[2] = -g_current_controller->args[2];
        }
        g_current_controller->args[1] += g_current_controller->args[0];
        g_current_controller->args[1] -= g_current_controller->args[2];
        g_current_controller->args[0] = g_current_controller->actor->x >> 8;
        if (actor->render & 0x10) {
            g_current_controller->records = (struct Pickup *)g_current_controller->args[0];
            g_current_controller->args[0] = g_current_controller->args[1];
            g_current_controller->args[1] = (u32)g_current_controller->records;
        }
    } while (g_current_controller->args[0] > g_current_controller->args[1]);
    other->action = 0x505;
}
