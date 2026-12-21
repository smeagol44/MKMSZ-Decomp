#include "contact_bounds.h"
#include "encounter_pose.h"
extern Actor *field_802C1900;
extern Actor *D_802C19C8;

int bridge_test_pose_region(EncounterRegion *region, short force)
{
    Actor *saved = field_802C1900;
    Actor *a = D_802C19C8;
    field_802C1900 = a;
    if (force != 0 || g_player_controller->action != 0x503) {
        u32 off = POSE_OFFSET(field_801AE460[region->part].x, 0x80);
        int ax = a->x;
        int x, result;
        if (!(a->render & 0x10))
            x = (int)(ax - off) >> 8;
        else
            x = (int)(off + ax) >> 8;
        result = player_overlaps_encounter_region(region, x,
            (int)(POSE_OFFSET(field_801AE460[region->part].y, 0x80) + D_802C19C8->y) >> 8);
        field_802C1900 = saved;
        return result;
    }
    field_802C1900 = saved;
    return 0x4000;
}
