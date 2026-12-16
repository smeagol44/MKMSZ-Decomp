#include "actors.h"
extern void func_802F360C(Actor *);
extern int animation_advance(Actor *);
extern void func_802F3698(int, int, int);

void func_802F3858(int count, int a, int b)
{
    Actor *actor = g_current_controller->actor;
    int i;

    for (i = 0; i < count; i++) {
        func_802F360C(actor);
        animation_advance(actor);
        func_802F3698(a, b, 2);
    }
}
