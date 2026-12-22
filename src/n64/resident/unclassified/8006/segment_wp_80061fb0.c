#include "actors.h"
extern void hit_blood_start(void), func_80062010(void);
void func_80061FB0(void)
{
    Controller *c = g_current_controller;
    if (c->actor->field78 != 0xB) {
        controller_clone_alloc(0x15, hit_blood_start);
    } else {
        c->args[7] += 0x1800;
        controller_clone_alloc(0x15, func_80062010);
    }
}
