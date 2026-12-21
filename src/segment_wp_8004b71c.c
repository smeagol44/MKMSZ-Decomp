#include "floor_search.h"

extern FloorSearchRow *field_800C2568;
extern int D_80290998;
extern signed char field_801AE580[];

int find_floor_by_span(int width, int x, int y)
{
    short best = -1;
    short i;
    for (i = 0; i < D_80290998; i++) {
        if (!field_801AE580[i])
            continue;
        if (x - (width >> 1) < field_800C2568[i].x + field_800C2568[i].points[0].dx)
            continue;
        if (field_800C2568[i].x + field_800C2568[i].points[field_800C2568[i].point_count - 1].dx
            < x + (width >> 1))
            continue;
        if (field_800C2568[i].y < y)
            continue;
        if (best == -1 || field_800C2568[i].y < field_800C2568[best].y)
            best = i;
    }
    return best;
}
