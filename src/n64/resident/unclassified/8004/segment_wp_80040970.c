#include "effect_spawn.h"
#include "action_calls.h"
void fire_god_advance_effect(void)
{
    int texture;
    Controller *owner = (Controller *)g_current_controller->field680;
    spawn_effect_from_actor(g_current_controller->actor->kind, 3, 70, 100, 40, &texture, 0x57A30);
    owner->attachment = g_current_controller->actor;
    g_current_controller->actor->owner = g_current_controller;
    g_current_controller->actor->owned_texture = texture;
    if (g_current_controller->args[1] == 0x10)
        g_current_controller->actor->x -= 0x5C00;
    else
        g_current_controller->actor->x += 0x5C00;
    animation_select_stream(1, 3);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(5000);
}
