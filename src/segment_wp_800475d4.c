#include "action_calls.h"
#include "restart.h"

extern void func_80047160(u16, int, int, int, int, int *, int);

void func_800475D4(void)
{
    int texture;
    Controller *c;
    Actor *a;
    Controller *owner = (Controller *)g_current_controller->field680;
    func_80047160(g_current_controller->actor->field78, 2, 126, 40, 40, &texture, 0x2E66C);
    if (g_current_controller->actor->render & 0x10)
        g_current_controller->actor->x += 0x200;
    else
        g_current_controller->actor->x -= 0x200;
    c = g_current_controller;
    c->actor->y += 0x200;
    a = c->actor;
    owner->field648 = a;
    a->texture102 = texture;
    c->actor->field4 = c;
    animation_select_stream(1, 2);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(5000);
}
