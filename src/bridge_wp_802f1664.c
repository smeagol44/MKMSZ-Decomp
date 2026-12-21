#include "contact_bounds.h"
#include "actors.h"
typedef struct {
    byte pad[0x2C];
    int x, y;
    byte pad34[0x14];
} BridgeRecord;
extern BridgeRecord *field_801AE460;
extern Actor *field_802C1900;
extern Actor *D_802C19C8;
int func_802F1664(int *rec, short flag)
{
    Actor *saved = field_802C1900;
    Actor *a = D_802C19C8;
    field_802C1900 = a;
    if (flag != 0 || g_player_controller->action != 0x503) {
        int off = (field_801AE460[*rec].x << 7 >> 8) << 8;
        int ax = a->x;
        int x, result;
        if (!(a->render & 0x10))
            x = (ax - off) >> 8;
        else
            x = (off + ax) >> 8;
        result = player_overlaps_encounter_region(rec, x,
            (((field_801AE460[*rec].y << 7 >> 8) << 8) + D_802C19C8->y) >> 8);
        field_802C1900 = saved;
        return result;
    }
    field_802C1900 = saved;
    return 0x4000;
}
