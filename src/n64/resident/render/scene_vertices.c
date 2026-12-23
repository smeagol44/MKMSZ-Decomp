#include "scene_geometry.h"

extern float field_802C1A08;
extern u32 arena_bump_alloc(u32);

typedef struct { float x, y, z; } Translation;

u32 scene_project_vertices(SceneVertex *in, int count)
{
    int i;
    Projected *out;
    float m00 = installed_rotation[0][0];
    float m01 = installed_rotation[0][1];
    float m02 = installed_rotation[0][2];
    float m10 = installed_rotation[1][0];
    float m11 = installed_rotation[1][1];
    float m12 = installed_rotation[1][2];
    float m20 = installed_rotation[2][0];
    float m21 = installed_rotation[2][1];
    float m22 = installed_rotation[2][2];

    out = (Projected *)arena_bump_alloc(count * sizeof(Projected));
    for (i = 0; i < count; i++) {
        float x = in[i].x;
        float y = in[i].y;
        float z = in[i].z;
        float tx, ty, tz, scale;
        short ix, iy;
        int iz;
        Translation *t = (Translation *)((u32)installed_rotation + sizeof(installed_rotation));

        /* Address the three words following the matrix with one base. */
        __asm__("" : "=r"(t) : "0"(t));

        tx = m00 * x;
        tx += m01 * y;
        tx += m02 * z;
        tx += t->x;
        out[i].x = (int)tx;

        ty = m10 * x;
        ty += m11 * y;
        ty += m12 * z;
        ty += t->y;
        out[i].y = (int)ty;

        tz = m20 * x;
        tz += m21 * y;
        tz += m22 * z;
        tz += t->z;
        tz = tz > 1.0f ? tz : 1.0f;

        /* Project the unrounded coordinates. The shared line keeps the
         * divide and first multiply adjacent in the -g build. */
        scale = field_802C1A08 / tz; ix = (int)(tx * scale); iy = (int)(ty * scale);
        iz = (int)tz;
        /* Keep the index and truncated depth live until these stores. */
        __asm__("" : : "r"(i), "r"(iz));
        out[i].z = iz;
        out[i].sx = ix;
        out[i].sy = iy;
    }
    return (u32)out;
}
