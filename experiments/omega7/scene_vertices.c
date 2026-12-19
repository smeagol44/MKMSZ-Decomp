/* Unmatched 8001A3B0 compiler experiment. */
#include "actors.h"
#include "transform.h"

extern float field_802C1A08;
extern u32 arena_bump_alloc(u32);

typedef struct { short x, y, z; } SceneVertex;
typedef struct { short x, y, z, sx, sy; } Projected;

u32 func_8001A3B0(SceneVertex *in, int count)
{
    int i;
    Projected *out;
    float m00 = field_801114F8[0][0];
    float m01 = field_801114F8[0][1];
    float m02 = field_801114F8[0][2];
    float m10 = field_801114F8[1][0];
    float m11 = field_801114F8[1][1];
    float m12 = field_801114F8[1][2];
    float m20 = field_801114F8[2][0];
    float m21 = field_801114F8[2][1];
    float m22 = field_801114F8[2][2];

    out = (Projected *)arena_bump_alloc(count * sizeof(Projected));
    for (i = 0; i < count; i++) {
        short x = in[i].x;
        short y = in[i].y;
        short z = in[i].z;
        float tx, ty, tz, scale;
        float *t = (float *)((u32)field_801114F8 + 0x24);
        tx = m00 * x + m01 * y + m02 * z + t[0];
        out[i].x = (int)tx;
        ty = m10 * x + m11 * y + m12 * z + t[1];
        out[i].y = (int)ty;
        tz = m20 * x + m21 * y + m22 * z + t[2];
        tz = tz > 1.0f ? tz : 1.0f;
        scale = field_802C1A08 / tz;
        out[i].z = (int)tz;
        out[i].sx = (int)(tx * scale);
        out[i].sy = (int)(ty * scale);
    }
    return (u32)out;
}
