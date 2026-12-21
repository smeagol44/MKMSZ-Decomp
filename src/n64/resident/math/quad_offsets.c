#include "actors.h"

typedef struct {
    short x, y;
    byte u, v;
    byte pad6[6];
} Corner;

typedef struct {
    byte pad[8];
    Corner corner[4];
} Quad;

void quad_write_corner_uv(Quad *q, int u, int v, int width, int height)
{
    int dx = q->corner[3].x - q->corner[0].x;
    int dy = q->corner[3].y - q->corner[0].y;
    if (dx < 0) {
        u -= 1U;
        if (u < 0) {
            u = 0;
            width -= 1U;
        }
    }
    if (dy < 0) {
        v -= 1U;
        if (v < 0) {
            v = 0;
            height -= 1U;
        }
    }
    if ((int)((u32)u + width) >= 256)
        width -= 1U;
    if ((int)((u32)v + height) >= 256)
        height -= 1U;
    q->corner[0].u = u;
    q->corner[0].v = v;
    q->corner[1].u = (u32)u + width;
    q->corner[1].v = v;
    q->corner[2].u = u;
    q->corner[2].v = (u32)v + height;
    q->corner[3].u = (u32)u + width;
    q->corner[3].v = (u32)v + height;
}
