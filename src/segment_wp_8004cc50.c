#include "actors.h"
extern void set_actor_channels(Actor *a, int value);
extern void controller_wait(int ticks);
extern void animation_rate_advance(void);
extern int func_80035260(Actor *a);
extern void func_8004CDF8(Actor *actor);
extern void func_8004CE6C(int);
extern int func_8004CF3C(Actor *, int);
extern signed char func_80064FA4(void);
extern void func_80080D40(int value, void *record);
extern byte field_802C1B88[];

int func_8004CC50(Actor *actor, u16 arg)
{
    int n = 0x40;
    u16 r;
    g_current_controller->field680 = g_current_controller->args[4];
    func_8004CE6C(arg);
    do {
        controller_wait(1);
        field_802C1B88[5] = func_80064FA4();
        func_80080D40(7, field_802C1B88);
        animation_rate_advance();
        if (func_80035260(g_current_controller->actor))
            func_8004CDF8(actor);
        if (n-- < 0)
            func_8004CDF8(actor);
        if (g_current_controller->field680)
            ((Process)g_current_controller->field680)();
        func_8004CE6C(arg);
        r = func_8004CF3C(actor, arg);
        set_actor_channels(g_current_controller->actor, n * 2);
    } while (r == 0x4000);
    return r;
}
