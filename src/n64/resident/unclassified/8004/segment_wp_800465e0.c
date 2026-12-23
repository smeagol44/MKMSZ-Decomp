#include "effect_spawn.h"
#include "action_calls.h"
void quan_chi_thrown_effect_partner(void)
{
    int texture;
    Controller *c;
    Actor *a;
    Controller *owner = (Controller *)g_current_controller->field680;
    spawn_effect_from_actor(g_current_controller->actor->kind, 10, 108, 110, 40, &texture, 0x4EBD0);
    c = g_current_controller;
    owner->attachment = c->actor;
    c->actor->owner = c;
    c->actor->owned_texture = texture;
    a = c->actor;
    if (a->render & 0x10)
        a->x -= (int)c->field684;
    else
        a->x += (int)c->field684;
    animation_select_stream(1, 10);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(5000);
}
