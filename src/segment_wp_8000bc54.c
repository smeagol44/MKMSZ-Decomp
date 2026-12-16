#include "actors.h"
extern void func_80008B48(void);
extern void func_8000B830(void);
extern void func_8000B898(void);
extern int func_8000BA60(int a, int b);
extern int func_80015F80(unsigned int n);
extern int func_80016008(int n);
extern void controller_wait(int ticks);
extern void actor_clear_motion(Actor *a);
extern void func_8002EB38(void);
extern byte *func_8002FE54(u16 bank, short index);
extern void animation_rate_init(u16 period);
extern void animation_rate_advance(void);
extern int func_800343E8(void);
extern int func_80035260(Actor *a);

void func_8000BC54(void)
{
    short dist;
    int a, b;

    if ((u16)func_800343E8() == 0x8000) {
        actor_clear_motion(g_current_controller->actor);
        func_8002FE54(0, 3);
        animation_rate_init(1);
        do {
            controller_wait(1);
            func_80008B48();
            animation_rate_advance();
        } while (*(int *)g_current_controller->stream);
    }
    dist = func_80015F80(600) + 0xC7;
    func_8002EB38();
    for (;;) {
        controller_wait(1);
        func_8000B898();
        animation_rate_advance();
        func_80008B48();
        if (!func_8000BA60(-(int)g_current_controller->field6A0, 0x60))
            break;
        a = g_current_controller->actor->x >> 8;
        b = g_player_controller->actor->x >> 8;
        if ((a - b < 0 ? b - a : a - b) > dist)
            break;
    }
    if (func_80035260(g_current_controller->actor)) {
        if (func_80016008(500) == 0x8000) {
            if (g_player_controller->actor->x > g_current_controller->actor->x)
                g_current_controller->actor->x = g_player_controller->actor->x + 0x1C200;
            else
                g_current_controller->actor->x = g_player_controller->actor->x - 0x1C200;
        }
    }
    func_8000B830();
}
