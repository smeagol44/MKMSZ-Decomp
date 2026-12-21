#include "contact_bounds.h"
#include "encounter_pose.h"
extern Actor *field_802C1900;

int earth_test_pose_region(EncounterRegion *region)
{
    u32 dx;
    int x, fx;
    if (g_player_controller->action != 0x503) {
        dx = POSE_OFFSET(field_8010BCA0[region->part].x, 0xE0);
        fx = field_802C1900->x;
        if (!(field_802C1900->render & 0x10)) x = (int)(fx - dx) >> 8;
        else x = (int)(dx + fx) >> 8;
        return player_overlaps_encounter_region(region, x,
            (int)(POSE_OFFSET(field_8010BCA0[region->part].y, 0xE0) + field_802C1900->y) >> 8);
    }
    return 0x4000;
}
