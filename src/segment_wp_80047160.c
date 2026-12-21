#include "action_calls.h"
#include "effect_spawn.h"

void func_80047160(int kind, int index, int fieldD8, int w, int h, int *texture, int offset)
{
    g_current_controller->arg0 = g_current_controller->actor->x;
    g_current_controller->records = (struct Pickup *)g_current_controller->actor->y;
    g_current_controller->args[0] = g_current_controller->actor->z;
    func_80046F74(kind, index, fieldD8, w, h, texture, offset);
}
