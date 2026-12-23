#include "actors.h"
typedef struct { int x, y, z, w; u16 flags; u16 pad; } Rec20;
typedef struct { int x, y, w; } Rec12;
extern Rec20 *D_800A025C[];
extern Rec12 stage_start_rows[];
extern int stage_id;
extern short g_stage_selector;
extern int front_layer;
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
        front_layer = w;
        D_802C19D8 = w + 1;
    } else {
        a->x = a->previous_x = stage_start_rows[stage_id].x;
        a->y = a->previous_y = stage_start_rows[stage_id].y;
        a->z = a->previous_z = 0;
        front_layer = stage_start_rows[stage_id].w;
        a->layer = front_layer;
        D_802C19D8 = front_layer + 1;
    }
}
