#include "floor_search.h"

extern FloorSearchRow *scene_floors;
extern int D_80290998;
extern signed char field_801AE580[];

int find_floor_by_span(int width, int x, int y)
{
    short best = -1;
    short i;
    for (i = 0; i < D_80290998; i++) {
        if (!field_801AE580[i])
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
