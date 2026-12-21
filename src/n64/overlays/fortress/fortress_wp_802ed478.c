#include "contact_bounds.h"
#include "encounter_pose.h"
extern EncounterPose *D_8011152C;
extern Actor *field_802C1900;

int fortress_test_boss_hit(EncounterRegion *region)
{
    u32 dx;
    int x, fx;
    dx = POSE_OFFSET(D_8011152C[region->part].x, *(short *)&field_802C1900->scale);
    fx = field_802C1900->x;
    if (!(field_802C1900->render & 0x10))
        x = (int)(fx - dx) >> 8;
    else
        x = (int)(dx + fx) >> 8;
    return player_overlaps_encounter_region(region, x,
        (int)(POSE_OFFSET(D_8011152C[region->part].y, *(short *)&field_802C1900->scale) + field_802C1900->y) >> 8);
}
