#include "floor_search.h"

extern FloorSearchRow *D_800C2568;
extern int D_80290998;

void actor_sample_floor_y(Actor *a)
{
    int best = 0x3E80;
    int px, py, i, j, y, d;

    a->sprite_y = 0x7D0000;
    px = a->x >> 8;
    py = a->y >> 8;
    for (i = 0; i < D_80290998; i++) {
        for (j = 0; j < D_800C2568[i].point_count; j++) {
            if (px < D_800C2568[i].x + D_800C2568[i].points[j].dx)
                break;
        }
        /* j can equal point_count. The first unused dx in the stock
         * records is zero and strictly left of the final endpoint. */
        if (D_800C2568[i].x + D_800C2568[i].points[j].dx < px)
            continue;
        if (j == 0)
            continue;
        y = D_800C2568[i].y + D_800C2568[i].points[j].dy;
        if (y < py)
            continue;
        d = y - py;
        if (d < best) {
            best = d;
            a->sprite_y = (u32)y << 8;
        }
    }
}
