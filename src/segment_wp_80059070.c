#include "action_calls.h"
extern void func_80053028(int, int, int, int), func_80053D28(void);
extern int func_8004B71C(int, int, int);
typedef struct {
    int field0;
    int field4;
    byte pad8[0xB0];
} Region;
extern Region *field_800C2568;

void func_80059070(void)
{
    Actor *actor = g_current_controller->actor;
    int y = func_8004B71C(0x30, actor->x >> 8, actor->y >> 8);
    int n, i, v;
    y = field_800C2568[y].field4 << 8;
    n = 0;
    func_80064B00(9, 0, func_80064FA4(), g_current_controller->actor->field78);
    func_80053028(0, 0, 1, 0);
    g_current_controller->action = 0x61E;
    animation_select_stream(0, 0x31);
    animation_rate_init(2);
    y -= 0xD200;
    actor->phase = -0x70000;
    actor->step = 0x1800;
    g_current_controller->field6B2 = 1;
    do {
        n++;
        animation_rate_advance();
        controller_wait(1);
    } while (actor->y > y);
    actor_clear_motion(actor);
    v = 0x2000;
    for (i = 0; i < 0x3A - n; i++) {
        if (!(i & 7))
            v = -v;
        actor->phase = v;
        animation_rate_advance();
        controller_wait(1);
    }
    g_current_controller->field6B2 = 0;
    g_current_controller->action = 0;
    func_80053D28();
}
