#include "action_calls.h"
extern void func_80047160(u16, int, int, int, int, int *, int);
void func_800465E0(void)
{
    int texture;
    Controller *c;
    Actor *a;
    Controller *owner = (Controller *)g_current_controller->field680;
    func_80047160(g_current_controller->actor->field78, 10, 108, 110, 40, &texture, 0x4EBD0);
    c = g_current_controller;
    owner->field648 = c->actor;
    c->actor->field4 = c;
    c->actor->texture102 = texture;
    a = c->actor;
    if (a->render & 0x10)
        a->x -= (int)c->field684;
    else
        a->x += (int)c->field684;
    animation_select_stream(1, 10);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(5000);
}
