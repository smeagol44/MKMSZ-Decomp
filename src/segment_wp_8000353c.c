#include "actors.h"
u32 arena_bump_alloc(u32 size);
u32 arena_top_reallocate(u32 payload, u32 size);
typedef struct { short x, y, z; } Vec3;
typedef struct { short x, y, z; u16 w; } Vtx8;
typedef struct { Vtx8 v[4]; u16 uv2, uv3; } Quad;
Vec3 *func_8000353C(Quad *quads, int n, int *out_count)
{
    Vec3 *out;
    Vec3 *dst;
    Vec3 *q;
    Vtx8 *v;
    Quad *r;
    int count, i, j, k;

    out = (Vec3 *)arena_bump_alloc(n * sizeof(Vec3) * 4);
    count = 0;
    for (k = 0; k < n; k++) {
        for (j = 0; j < 4; j++) {
            v = &quads[k].v[j];
            for (i = 0; i < count; i++) {
                q = &out[i];
                if (v->x == q->x && v->y == q->y && v->z == q->z) {
                    v->x = i;
                    break;
                }
            }
            if (i == count) {
                out[count].x = v->x;
                out[count].y = v->y;
                out[count].z = v->z;
                v->x = count;
                count++;
            }
        }
        quads[k].v[0].y = (quads[k].v[2].w & 0xFF) << 5;
        quads[k].v[0].z = ((quads[k].v[2].w >> 8) & 0xFF) << 5;
        quads[k].v[1].y = (quads[k].v[3].w & 0xFF) << 5;
        quads[k].v[1].z = ((quads[k].v[3].w >> 8) & 0xFF) << 5;
        quads[k].v[2].y = (quads[k].uv2 & 0xFF) << 5;
        quads[k].v[2].z = ((quads[k].uv2 >> 8) & 0xFF) << 5;
        quads[k].v[3].y = (quads[k].uv3 & 0xFF) << 5;
        quads[k].v[3].z = ((quads[k].uv3 >> 8) & 0xFF) << 5;
    }
    arena_top_reallocate((u32)out, count * sizeof(Vec3));
    *out_count = count;
    return out;
}
