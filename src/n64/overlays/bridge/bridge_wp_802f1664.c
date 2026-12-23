#include "contact_bounds.h"
#include "encounter_pose.h"
extern Actor *encounter_actor;
extern Actor *bridge_boss_actor;

int bridge_test_pose_region(EncounterRegion *region, short force)
{
    Actor *saved = encounter_actor;
    Actor *a = bridge_boss_actor;
    encounter_actor = a;
    if (force != 0 || g_player_controller->action != 0x503) {
        u32 off = POSE_OFFSET(bridge_boss_pose[region->part].x, 0x80);
        int ax = a->x;
        int x, result;
        if (!(a->render & 0x10))
            x = (int)(ax - off) >> 8;
        else
            x = (int)(off + ax) >> 8;
        result = player_overlaps_encounter_region(region, x,
            (int)(POSE_OFFSET(bridge_boss_pose[region->part].y, 0x80) + bridge_boss_actor->y) >> 8);
        encounter_actor = saved;
        return result;
    }
    encounter_actor = saved;
    return 0x4000;
}
