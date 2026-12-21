#include "actors.h"
int actor_top_pixels(Actor *a);
int actor_bottom_pixels(Actor *a);
void actor_store_vertical_extents(Actor *a)
{
    int lo = 0xFFF00001; int hi = 0x7FFFFFFF;
    g_current_controller->args[4] = hi;
    g_current_controller->args[5] = lo;
    g_current_controller->args[4] = actor_top_pixels(a);
    g_current_controller->args[5] = actor_bottom_pixels(a);
}
