#include "contact_bounds.h"
#include "encounter_pose.h"
extern Actor *encounter_actor;

int earth_test_pose_region(EncounterRegion *region)
{
    u32 dx;
    int x, fx;
    if (g_player_controller->action != 0x503) {
        dx = POSE_OFFSET(earth_boss_pose[region->part].x, 0xE0);
        fx = encounter_actor->x;
        if (!(encounter_actor->render & 0x10)) x = (int)(fx - dx) >> 8;
        else x = (int)(dx + fx) >> 8;
        return player_overlaps_encounter_region(region, x,
            (int)(POSE_OFFSET(earth_boss_pose[region->part].y, 0xE0) + encounter_actor->y) >> 8);
    }
    return 0x4000;
}
