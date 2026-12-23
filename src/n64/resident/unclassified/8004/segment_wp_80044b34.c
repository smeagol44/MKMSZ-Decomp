#include "action_calls.h"

void actor_step_with_partner(int dx, int dy)
{
    Controller *saved;
    Actor *partner;
    animation_advance((byte *)g_current_controller->actor);
    saved = g_current_controller;
    partner = saved->attachment;
    g_current_controller = partner->owner;
    animation_advance((byte *)partner);
    if (partner->render & 0x10)
        partner->x = saved->actor->x - dx;
    else
        partner->x = saved->actor->x + dx;
    partner->y = saved->actor->y + dy;
    g_current_controller = saved;
}
