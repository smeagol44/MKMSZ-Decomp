#include "effect_spawn.h"
#include "action_calls.h"


void shinnok_held_effect_4(void)
{
    int texture;
    Controller *c;
    Actor *a;
    Controller *owner = (Controller *)g_current_controller->field680;
    spawn_effect_from_actor(g_current_controller->actor->kind, 4, 126, 100, 40, &texture, 0x2E66C);
    if (g_current_controller->actor->render & 0x10)
        g_current_controller->actor->x -= (int)g_current_controller->field684;
    else
        g_current_controller->actor->x += (int)g_current_controller->field684;
    c = g_current_controller;
    c->actor->y += *(int *)((byte *)c + 0x688);
    a = c->actor;
    owner->attachment = a;
    a->owned_texture = texture;
    c->actor->owner = c;
    animation_select_stream(1, 4);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(5000);
}
