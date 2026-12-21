#include "action_calls.h"
#include "effect_spawn.h"

void spawn_effect_from_actor(int kind, int index, int fieldD8, int width, int height,
                             int *texture, int palette_offset)
{
    g_current_controller->arg0 = g_current_controller->actor->x;
    g_current_controller->records = (struct Pickup *)g_current_controller->actor->y;
    g_current_controller->args[0] = g_current_controller->actor->z;
    spawn_effect_from_args(kind, index, fieldD8, width, height, texture, palette_offset);
}
