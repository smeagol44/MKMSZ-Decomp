#include "actors.h"
#include "restart.h"
extern int func_80004D18(void);
extern void func_80008590(void);
extern void func_8000B830(void);
extern void func_8000B898(void);
extern void controller_wait(int ticks);
extern void animation_rate_advance(void);
extern void func_80031EF0(Actor *actor);
extern void func_80008B48(void);
extern int func_8000BA60(int, int);
extern int func_800343E8(void);
extern void func_80007C48(void);
extern short field_802E7DE8;
int func_80004800(u16 *count, short limit)
{
    int a, b, d;
    g_current_controller->saved_entry = (Process)func_80004800;
    func_80031EF0(g_current_controller->actor);
    if (func_8000BA60(-(int)g_current_controller->field6A0, 0x60)) {
        func_80008590();
        do {
            if ((u16)func_800343E8() == 0x4000) {
                RESUME(func_80007C48);
                controller_wait(1);
            } else
                controller_wait(1);
            func_8000B898();
            animation_rate_advance();
            func_80008B48();
            if (field_802E7DE8) {
                controller_wait(1);
                func_8000B830();
            }
            if (!func_8000BA60(-(int)g_current_controller->field6A0, 0x60)) break;
            a = g_current_controller->actor->x >> 8;
            b = g_player_controller->actor->x >> 8;
            d = a - b;
            if (d < 0) d = b - a;
            if (d < limit) break;
        } while (--*count);
    }
    return func_80004D18() & 0xFFFF;
}
