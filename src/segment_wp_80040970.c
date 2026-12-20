#include "action_calls.h"
extern void func_80047160(u16, int, int, int, int, int *, int);
void func_80040970(void)
{
    int texture;
    Controller *owner = (Controller *)g_current_controller->field680;
    func_80047160(g_current_controller->actor->field78, 3, 70, 100, 40, &texture, 0x57A30);
    owner->field648 = g_current_controller->actor;
    g_current_controller->actor->field4 = g_current_controller;
    g_current_controller->actor->texture102 = texture;
    if (g_current_controller->args[1] == 0x10)
        g_current_controller->actor->x -= 0x5C00;
    else
        g_current_controller->actor->x += 0x5C00;
    animation_select_stream(1, 3);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(5000);
}
