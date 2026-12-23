#include "contact_bounds.h"
#include "encounter_pose.h"
extern EncounterPose *fortress_boss_pose;
extern Actor *encounter_actor;

int fortress_test_boss_hit(EncounterRegion *region)
{
    u32 dx;
    int x, fx;
    dx = POSE_OFFSET(fortress_boss_pose[region->part].x, *(short *)&encounter_actor->scale);
    fx = encounter_actor->x;
    if (!(encounter_actor->render & 0x10))
        x = (int)(fx - dx) >> 8;
    else
        x = (int)(dx + fx) >> 8;
    return player_overlaps_encounter_region(region, x,
        (int)(POSE_OFFSET(fortress_boss_pose[region->part].y, *(short *)&encounter_actor->scale) + encounter_actor->y) >> 8);
}
