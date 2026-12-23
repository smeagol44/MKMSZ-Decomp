/* Finding the floor below a point. */
#include "floor_search.h"

extern FloorSearchRow *scene_floors;
extern int D_80290998;
extern signed char scene_floor_active[];
extern FloorSearchRow *D_800C2568;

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

int find_floor_by_span(int width, int x, int y)
{
    short best = -1;
    short i;
    for (i = 0; i < D_80290998; i++) {
        if (!scene_floor_active[i])
            continue;
        if (x - (width >> 1) < scene_floors[i].x + scene_floors[i].points[0].dx)
            continue;
        if (scene_floors[i].x + scene_floors[i].points[scene_floors[i].point_count - 1].dx
            < x + (width >> 1))
            continue;
        if (scene_floors[i].y < y)
            continue;
        if (best == -1 || scene_floors[i].y < scene_floors[best].y)
            best = i;
    }
    return best;
}
