#include "effect_spawn.h"
#include "action_calls.h"
#include "restart.h"


void shinnok_held_effect_2(void)
{
    int texture;
    Controller *c;
    Actor *a;
    Controller *owner = (Controller *)g_current_controller->field680;
    spawn_effect_from_actor(g_current_controller->actor->kind, 2, 126, 40, 40, &texture, 0x2E66C);
    if (g_current_controller->actor->render & 0x10)
        g_current_controller->actor->x += 0x200;
    else
        g_current_controller->actor->x -= 0x200;
    c = g_current_controller;
    c->actor->y += 0x200;
    a = c->actor;
    owner->attachment = a;
    a->owned_texture = texture;
    c->actor->owner = c;
    animation_select_stream(1, 2);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(5000);
}
