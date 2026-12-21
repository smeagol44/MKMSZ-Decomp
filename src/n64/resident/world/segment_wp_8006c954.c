#include "contact_bounds.h"
#include "encounter_pose.h"
extern Actor *field_802C1900;

int encounter_test_pose_region(EncounterRegion *region, short force)
{
    u32 off;
    int fx, x;
    if (!force && g_player_controller->action == 0x503) return 0x4000;
    off = POSE_OFFSET(field_802ECD70[region->part].x, 0x70);
    fx = field_802C1900->x;
    if (!(field_802C1900->render & 0x10)) x = (int)(fx - off) >> 8;
    else x = (int)(off + fx) >> 8;
    return player_overlaps_encounter_region(region, x,
        (int)(POSE_OFFSET(field_802ECD70[region->part].y, 0x70) + field_802C1900->y) >> 8);
}
