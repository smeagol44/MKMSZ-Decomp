#include "action_calls.h"
#include "event_region.h"
#include "moving_record.h"
#include "trigger_switch.h"

extern int D_802ECD7C;
extern short g_stage_selector;
extern byte field_800C2458[], field_801AE580[];
extern Trigger *scene_trigger;

void temple_end_boss_defeat(void)
{
    field_800C2458[5] = 0;
}

void temple_open_shaft(void)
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

        scene_objects[299].field38 = 0;
        scene_objects[300].field38 = 0;
        scene_objects[301].field38 = 2;
        scene_objects[302].field38 = 1;
        scene_objects[303].field38 = 0;
        scene_objects[304].field38 = 1;
        scene_objects[240].field38 = 1;
        scene_objects[241].field38 = 1;
        scene_objects[247].field38 = 1;
        scene_objects[248].field38 = 1;
        scene_objects[249].field38 = 1;
        scene_objects[255].field38 = 1;
        scene_objects[265].field38 = 1;
        scene_objects[226].field38 += 3;
        scene_objects[221].field38 += 3;
        scene_objects[225].field38 += 3;
        scene_trigger[14].active = 1;
        scene_trigger[19].active = 0;
        controller_exit_current();
    }
}
