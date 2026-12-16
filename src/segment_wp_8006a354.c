#include "actors.h"
typedef struct { u32 field0; byte pad4[7]; byte fieldB; } SoundParams16;
extern int func_800343E8(void);
extern signed char func_80065200(int x);
extern void func_80064EC8(int slot, int arg, int value, SoundParams16 *params);
extern int func_800672B0(void);
extern int func_80067754(void);
extern void func_8002830C(int a, void *b);
extern void func_80028794(int ticks);
extern int D_8009A8D8;
extern SoundParams16 D_802C1188;
extern Actor *D_802C1900;
extern byte D_80037C80[];
extern byte D_8006BCD0[];

int func_8006A354(void)
{
    int flag = 0;
    int frame;
    u32 *stream = (u32 *)g_current_controller->stream;
    u32 word;

    do {
        if ((!flag && (func_800343E8() & 0xFFFF) == 0x8000) ||
            (flag && (func_800343E8() & 0xFFFF) == 0x4000))
            flag ^= 1;
        if (!flag)
            frame = func_800672B0();
        else
            frame = func_80067754();
        if (D_8009A8D8 != 0 && ((frame == 14 | frame == 32) || frame == 0x35)) {
            g_current_controller->actor = (Actor *)1;
            g_current_controller->args[6] = 1;
            func_8002830C(0x15, D_80037C80);
            D_802C1188.field0 = 0x100;
            D_802C1188.fieldB = 1;
            func_80064EC8(0xBB, 0, func_80065200(D_802C1900->x), &D_802C1188);
            if (frame == 32)
                g_current_controller->args[6] = 6;
            else
                g_current_controller->args[6] = 11;
            func_8002830C(0x15, D_8006BCD0);
            g_current_controller->actor = D_802C1900;
        }
        func_80028794(2);
    } while ((!flag && frame < (int)(((stream[1] >> 24) | (((int)stream[1] >> 8) & 0xff00) |
                           ((stream[1] << 8) & 0xff0000) | ((stream[1] << 24) & 0xff000000)) - 1)) ||
             ((flag != 0) & (frame >= 2)));
    return flag;
}
