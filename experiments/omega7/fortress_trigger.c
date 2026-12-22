#include "trigger_switch.h"

extern Trigger *scene_blocks;

void func_802EFD2C(void)
{
    register Trigger *s __asm__("$3") = scene_blocks;
    Actor *a;
    int x;
    s[23].width = 0x80;
    s[23].height = 0x40;
    a = g_current_controller->actor;
    x = a->x >> 8;
    if (a->render & 0x10)
        x -= 0x3A;
    else
        x += 0x3A;
    s[23].x = x;
    scene_blocks[23].y = g_current_controller->actor->y >> 8;
}
