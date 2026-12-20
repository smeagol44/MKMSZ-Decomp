#include "action_calls.h"

extern void func_80047160(u16, int, int, int, int, int *, int);

void func_80047AD0(void)
{
    int texture;
    Controller *c;
    Actor *a;
    Controller *owner = (Controller *)g_current_controller->field680;
    func_80047160(g_current_controller->actor->field78, 4, 126, 100, 40, &texture, 0x2E66C);
    if (g_current_controller->actor->render & 0x10)
        g_current_controller->actor->x -= (int)g_current_controller->field684;
    else
        g_current_controller->actor->x += (int)g_current_controller->field684;
    c = g_current_controller;
    c->actor->y += *(int *)((byte *)c + 0x688);
    a = c->actor;
    owner->field648 = a;
    a->texture102 = texture;
    c->actor->field4 = c;
    animation_select_stream(1, 4);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(5000);
}
