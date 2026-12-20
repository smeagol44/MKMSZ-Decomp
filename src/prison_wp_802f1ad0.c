#include "action_calls.h"
extern int prison_player_in_trigger(int);
extern int view_scale;
extern byte prison_802F2710;
extern byte prison_802F271C;

void prison_blend_trigger_zoom(void)
{
    /* The blend tops out at 255/256. Keep truncation on both ramps. */
    short blend = 0;
    int trigger_index = g_current_controller->arg0;
    int target_scale = *(int *)&g_current_controller->records;

    while (prison_player_in_trigger(trigger_index) && !prison_802F2710) {
        while (prison_player_in_trigger(trigger_index) && !prison_802F2710) {
            blend += 16;
            if (blend >= 0x100) blend = 0xFF;
            view_scale = (((0x100 - (blend & 0xFF)) << 9) + (blend & 0xFF) * target_scale) >> 8;
            controller_wait(2);
        }
        while (!prison_player_in_trigger(trigger_index) && view_scale != 0x200 && !prison_802F2710) {
            blend -= 16;
            if (blend < 0) blend = 0;
            view_scale = (((0x100 - (blend & 0xFF)) << 9) + (blend & 0xFF) * target_scale) >> 8;
            controller_wait(2);
        }
    }
    if (!prison_802F2710) view_scale = 0x200;
    prison_802F271C = 0;
    controller_exit_current();
}
