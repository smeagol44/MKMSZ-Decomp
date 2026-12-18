#include "action_calls.h"
extern void func_80001F8C(short, short, short, short, u16, u16, u16, u16);
extern int field_8009A928, field_8009A92C, field_8009FC54;
extern short field_8009FC14[32];

void func_80037A24(int level)
{
    /* The actor word holds a tick count for the shake processes. */
    int delay = (int)g_current_controller->actor;
    int cycles = g_current_controller->args[6];
    int i, cycle;
    int vertical, horizontal;

    if (field_8009FC54 && field_8009FC54 >= level)
        level = 0u - level;
    else
        field_8009FC54 = level;
    /* The two pulse widths are min(8, abs(level)) and max(1, 8 - abs(level)). */
    if ((level != 0) & (delay > 0)) {
        if (cycles > 0)
            func_80001F8C(1, (u32)delay * cycles * 16,
                          (level >= 0 ? level > 8 : (int)(0u - level) > 8) ? 8 :
                          (level >= 0 ? (short)level : (short)(0u - level)),
                          (level >= 0 ? 8 - level <= 0 : 8 + level <= 0) ? 1 :
                          (level >= 0 ? 8 - level : 8 + level),
                          0, 0, 1, 1);
    }
    for (cycle = 0; cycle < cycles; cycle++) {
        /* A competing shake can change the active level during each wait. */
        i = 0;
        do {
            if (!field_8009FC54) {
                level = 0u - level;
                field_8009FC54 = level;
            } else if (level > 0 && field_8009FC54 != level)
                level = 0u - level;
            if (level > 0) {
                vertical = field_8009FC14[i++] * level;
                horizontal = field_8009FC14[i++] * level;
                field_8009A928 = vertical;
                field_8009A92C = horizontal;
            } else {
                i += 2;
            }
            controller_wait((u16)delay);
        } while (i < 32);
    }
    if (field_8009FC54 == level) {
        field_8009A928 = 0;
        field_8009A92C = 0;
        field_8009FC54 = 0;
    }
    func_80028564();
}
