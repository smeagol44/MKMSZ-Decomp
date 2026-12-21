#include "contact_bounds.h"
#include "action_calls.h"
extern Actor *field_802C1900;
typedef struct {
    byte pad[0x2C];
    int x, y;
    byte pad34[0x14];
} Record48;
extern Record48 *field_802ECD70;

int func_8006C954(int *index, short force)
{
    int fx, off, x;
    if (!force && g_player_controller->action == 0x503) return 0x4000;
    off = (field_802ECD70[*index].x * 0x70 >> 8) << 8;
    fx = field_802C1900->x;
    if (!(field_802C1900->render & 0x10)) x = (fx - off) >> 8;
    else x = (off + fx) >> 8;
    return player_overlaps_encounter_region(index, x,
        (((field_802ECD70[*index].y * 0x70 >> 8) << 8) + field_802C1900->y) >> 8);
}
