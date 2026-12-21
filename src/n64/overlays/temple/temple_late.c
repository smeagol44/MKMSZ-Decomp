#include "action_calls.h"
#include "event_region.h"
#include "moving_record.h"
#include "trigger_switch.h"

extern int D_802ECD7C;
extern short g_stage_selector;
extern byte field_800C2458[], field_801AE580[];
extern Trigger *scene_trigger;

void func_802ECEEC(void)
{
    field_800C2458[5] = 0;
}

void func_802EEF28(void)
{
    int target = 0x78300;
    D_802ECD7C = 0;
    for (;;) {
        controller_wait(180);
        if (!g_player_controller)
            continue;
        if (g_player_controller->actor->y <= 0x7000 && g_stage_selector < 2)
            continue;

        field_80111FF0[0].h = 1;
        D_80111530[0].h = 1;
        D_80111530[0].w = 2;
        field_800C2458[6] = field_800C2458[7] = field_800C2458[14] = field_800C2458[15] = 1;
        field_801AE580[6] = 0;
        D_802ECD7C = target;

        field_80111FF8[299].field38 = 0;
        field_80111FF8[300].field38 = 0;
        field_80111FF8[301].field38 = 2;
        field_80111FF8[302].field38 = 1;
        field_80111FF8[303].field38 = 0;
        field_80111FF8[304].field38 = 1;
        field_80111FF8[240].field38 = 1;
        field_80111FF8[241].field38 = 1;
        field_80111FF8[247].field38 = 1;
        field_80111FF8[248].field38 = 1;
        field_80111FF8[249].field38 = 1;
        field_80111FF8[255].field38 = 1;
        field_80111FF8[265].field38 = 1;
        field_80111FF8[226].field38 += 3;
        field_80111FF8[221].field38 += 3;
        field_80111FF8[225].field38 += 3;
        scene_trigger[14].active = 1;
        scene_trigger[19].active = 0;
        controller_exit_current();
    }
}
