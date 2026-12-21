#include "contact_bounds.h"
#include "action_calls.h"
typedef struct { byte pad0[0x2C]; int x, y; byte pad34[0x14]; } Region48;
extern Region48 *field_8010BCA0;
extern Actor *field_802C1900;

int func_80066EB0(int *region)
{
    int dx, x, fx;
    if (g_player_controller->action != 0x503) {
        dx = field_8010BCA0[*region].x * 0xE0 >> 8 << 8;
        fx = field_802C1900->x;
        if (!(field_802C1900->render & 0x10)) x = (fx - dx) >> 8;
        else x = (dx + fx) >> 8;
        return player_overlaps_encounter_region(region, x,
            ((field_8010BCA0[*region].y * 0xE0 >> 8 << 8) + field_802C1900->y) >> 8);
    }
    return 0x4000;
}
