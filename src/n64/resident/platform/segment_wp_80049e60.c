#include "actors.h"

extern u32 func_80032C2C(u32 *index, u32 *table);
extern u32 func_80032C5C(u32 **out);
extern u32 func_80032C98(u32 **out);
extern u16 func_800344F4(Actor *a);
extern u16 func_8003CCF8(Actor *a, u16 x, u16 y);
extern volatile u32 field_802C0CE8;

int func_80049E60(u16 x, u16 y, u16 *list)
{
    u16 now;
    u32 r = 0;
    u16 facing;
    u16 count;
    u32 key;
    u32 *table;
    u32 index;
    u32 n, c;
    Actor *a;

    a = g_current_controller->actor;
    now = field_802C0CE8;

    if (func_8003CCF8(a, x, y) == 2)
        return 0x4000;
    count = *list++;
    if (count == 0)
        return 0x8000;
    facing = func_800344F4(g_current_controller->actor);
    if (*list >= 6)
        index = func_80032C98(&table);
    else
        index = func_80032C5C(&table);
    if (facing == 0x4000)
        list += 6;
    n = now;
    c = count;
    for (;;) {
        key = *list++;
        if (key == 0) {
            if (n - (u16)r > c)
                return 0x4000;
            return 0x8000;
        }
        r = func_80032C2C(&index, table);
        if (key != (r >> 16))
            return 0x4000;
    }
}
