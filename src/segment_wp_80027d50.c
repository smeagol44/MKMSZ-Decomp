#include "actors.h"
typedef struct { short dx, dy; int pad; } FloorPt;
typedef struct { int x, y, pad8; int count; FloorPt pts[21]; } Floor;
typedef struct { byte pad0[0xC]; int floor; byte pad10[0x1C]; int x, y; } FloorActor;
extern Floor *D_800C2568;
extern int D_80290998;

void func_80027D50(FloorActor *a)
{
    int best = 0x3E80;
    int px, py, i, j, y, d;

    a->floor = 0x7D0000;
    px = a->x >> 8;
    py = a->y >> 8;
    for (i = 0; i < D_80290998; i++) {
        for (j = 0; j < D_800C2568[i].count; j++) {
            if (px < D_800C2568[i].x + D_800C2568[i].pts[j].dx)
                break;
        }
        if (D_800C2568[i].x + D_800C2568[i].pts[j].dx < px)
            continue;
        if (j == 0)
            continue;
        y = D_800C2568[i].y + D_800C2568[i].pts[j].dy;
        if (y < py)
            continue;
        d = y - py;
        if (d < best) {
            best = d;
            a->floor = y << 8;
        }
    }
}
