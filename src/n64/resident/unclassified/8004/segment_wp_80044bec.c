#include "effect_spawn.h"
#include "action_calls.h"
extern int stage_id;

void quan_chi_palette_effect(void)
{
    int texture;
    Controller *owner = (Controller *)g_current_controller->field680;
    if (stage_id != 4)
        spawn_effect_from_actor(g_current_controller->actor->kind, 1, 108, 84, 118, &texture, 0x4EBD0);
    else
        spawn_effect_from_actor(g_current_controller->actor->kind, 1, 108, 84, 118, &texture, 0x1CEBC);
    owner->attachment = g_current_controller->actor;
    g_current_controller->actor->owner = g_current_controller;
    g_current_controller->actor->owned_texture = texture;
    animation_select_stream(1, 1);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(5000);
}
