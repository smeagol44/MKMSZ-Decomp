#include "actors.h"
void controller_wait(int ticks);
extern int *scene_trigger;
extern int D_802F1194[];
extern int D_802F1214[];
void test_arena_toggle_triggers(void)
{
    int *p = D_802F1194;
    int *q = D_802F1214;
    int a = scene_trigger[0xB4 / 4];
    int b = scene_trigger[0xF0 / 4];
    for (;;) {
        p[0] = a;
        q[0] = b;
        q[-2] = 7;
        p[-2] = 7;
        controller_wait(900);
        q[-2] = 0;
        p[-2] = 0;
        controller_wait(900);
        controller_wait(2);
    }
}
