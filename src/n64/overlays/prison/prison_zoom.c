#include "action_calls.h"
extern void prison_blend_trigger_zoom(void), prison_wait_for_trigger_21_exit(void);
extern short g_stage_selector, prison_802F271E;
extern byte prison_802F271C, prison_802F2710;

void prison_start_trigger_zoom(int index)
{
    if (!prison_802F271C && !prison_802F2710) {
        prison_802F271C = 1;
        g_current_controller->arg0 = index;
        /* The zoom child reads +0x6F8 as a target scale. An unknown
         * index returns with the latch set and without a child. */
        switch (index) {
        case 20:
            *(int *)&g_current_controller->records = 1024;
            break;
        case 21:
            if (!prison_802F271E && g_stage_selector < 9) {
                prison_802F271E = 1;
                controller_clone_alloc(0x15, prison_wait_for_trigger_21_exit);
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
        controller_clone_alloc(0x15, prison_blend_trigger_zoom);
    }
}
