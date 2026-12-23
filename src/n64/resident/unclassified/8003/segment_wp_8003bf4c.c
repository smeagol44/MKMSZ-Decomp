#include "actors.h"
typedef struct { int x, y, z, w; u16 flags; u16 pad; } Rec20;
typedef struct { int x, y, w; } Rec12;
extern Rec20 *D_800A025C[];
extern Rec12 field_800A0284[];
extern int stage_id;
extern short g_stage_selector;
extern int field_802C0FF0;
extern int D_802C19D8;
void fighter_set_checkpoint_position(Actor *a)
{
    if (g_stage_selector >= 2) {
        int w;
        a->x = a->previous_x = D_800A025C[stage_id][g_stage_selector - 1].x;
        a->y = a->previous_y = D_800A025C[stage_id][g_stage_selector - 1].y;
        a->z = a->previous_z = D_800A025C[stage_id][g_stage_selector - 1].z;
        a->layer = w = D_800A025C[stage_id][g_stage_selector - 1].w;
        a->render |= D_800A025C[stage_id][g_stage_selector - 1].flags;
        field_802C0FF0 = w;
        D_802C19D8 = w + 1;
    } else {
        a->x = a->previous_x = field_800A0284[stage_id].x;
        a->y = a->previous_y = field_800A0284[stage_id].y;
        a->z = a->previous_z = 0;
        field_802C0FF0 = field_800A0284[stage_id].w;
        a->layer = field_802C0FF0;
        D_802C19D8 = field_802C0FF0 + 1;
    }
}
