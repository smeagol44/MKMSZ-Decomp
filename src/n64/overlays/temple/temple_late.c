#include "action_calls.h"
#include "event_region.h"
#include "moving_record.h"
#include "trigger_switch.h"

extern int D_802ECD7C;
extern short g_stage_selector;
extern byte scene_block_active[], scene_floor_active[];
extern Trigger *scene_trigger;

void temple_end_boss_defeat(void)
{
    scene_block_active[5] = 0;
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

        moving_records[0].active = 1;
        moving_record_starts[0].active = 1;
        moving_record_starts[0].w = 2;
        scene_block_active[6] = scene_block_active[7] = scene_block_active[14] = scene_block_active[15] = 1;
        scene_floor_active[6] = 0;
        D_802ECD7C = target;

        scene_objects[299].flags = 0;
        scene_objects[300].flags = 0;
        scene_objects[301].flags = 2;
        scene_objects[302].flags = 1;
        scene_objects[303].flags = 0;
        scene_objects[304].flags = 1;
        scene_objects[240].flags = 1;
        scene_objects[241].flags = 1;
        scene_objects[247].flags = 1;
        scene_objects[248].flags = 1;
        scene_objects[249].flags = 1;
        scene_objects[255].flags = 1;
        scene_objects[265].flags = 1;
        scene_objects[226].flags += 3;
        scene_objects[221].flags += 3;
        scene_objects[225].flags += 3;
        scene_trigger[14].active = 1;
        scene_trigger[19].active = 0;
        controller_exit_current();
    }
}
