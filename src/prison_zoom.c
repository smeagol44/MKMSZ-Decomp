#include "action_calls.h"
extern void func_802F1AD0(void), func_802F1C6C(void);
extern short g_stage_selector, prison_802F271E;
extern byte prison_802F271C, prison_802F2710;

void func_802F1D58(int index)
{
    if (!prison_802F271C && !prison_802F2710) {
        prison_802F271C = 1;
        g_current_controller->arg0 = index;
        switch (index) {
        case 20:
            *(int *)&g_current_controller->records = 1024;
            break;
        case 21:
            if (!prison_802F271E && g_stage_selector < 9) {
                prison_802F271E = 1;
                controller_clone_alloc(0x15, func_802F1C6C);
            }
            *(int *)&g_current_controller->records = 600;
            break;
        case 22:
            *(int *)&g_current_controller->records = 600;
            break;
        case 23:
            *(int *)&g_current_controller->records = 800;
            break;
        default:
            return;
        }
        controller_clone_alloc(0x15, func_802F1AD0);
    }
}
