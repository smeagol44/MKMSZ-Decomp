#include "action_calls.h"
extern int func_802F1A40(int);
extern int view_scale;
extern byte prison_802F2710;
extern byte prison_802F271C;

void func_802F1AD0(void)
{
    short level = 0;
    int arg = g_current_controller->arg0;
    int target = *(int *)&g_current_controller->records;

    while (func_802F1A40(arg) && !prison_802F2710) {
        while (func_802F1A40(arg) && !prison_802F2710) {
            level += 16;
            if (level >= 0x100) level = 0xFF;
            view_scale = (((0x100 - (level & 0xFF)) << 9) + (level & 0xFF) * target) >> 8;
            controller_wait(2);
        }
        while (!func_802F1A40(arg) && view_scale != 0x200 && !prison_802F2710) {
            level -= 16;
            if (level < 0) level = 0;
            view_scale = (((0x100 - (level & 0xFF)) << 9) + (level & 0xFF) * target) >> 8;
            controller_wait(2);
        }
    }
    if (!prison_802F2710) view_scale = 0x200;
    prison_802F271C = 0;
    func_80028564();
}
