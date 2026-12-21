#include "scene_geometry.h"

#include "view_point.h"
extern int field_80111DBC;

/* The flag pair order comes from transform_install_rotation. Keep the
 * second and third accumulations on the same line in each nontrivial
 * Y/Z product. The debug profile uses that boundary to schedule FP stalls. */
void transform_view_triangle(SceneVertex *v0, SceneVertex *v1, SceneVertex *v2,
                             ViewPoint *p, ViewPoint *q, ViewPoint *r)
{
    u32 flags = field_80111DBC;
    float ax = v0->x, bx = v1->x, cx = v2->x;
    float ay = v0->y, by = v1->y, cy = v2->y;
    float az = v0->z, bz = v1->z, cz = v2->z;
    float a, b, c;

    if (flags & 2) {
        c = a = b = 0.0f;
    } else if (flags & 1) {
        a = ax; b = bx; c = cx;
    } else {
        float m = field_801114F8[0][0]; a = m * ax; b = m * bx; c = m * cx;
    }
    flags >>= 2;
    if (!(flags & 2)) {
        if (flags & 1) {
            a += ay; b += by; c += cy;
        } else {
            float m = field_801114F8[0][1]; a += m * ay;
            b += m * by; c += m * cy;
        }
    }
    flags >>= 2;
    if (!(flags & 2)) {
        if (flags & 1) {
            a += az; b += bz; c += cz;
        } else {
            float m = field_801114F8[0][2]; a += m * az;
            b += m * bz; c += m * cz;
        }
    }
    flags >>= 2;
    a += field_8011151C; b += field_8011151C; c += field_8011151C;
    p->x = a; q->x = b; r->x = c;

    if (flags & 2) {
        c = a = b = 0.0f;
    } else if (flags & 1) {
        a = ax; b = bx; c = cx;
    } else {
        float m = field_801114F8[1][0]; a = m * ax; b = m * bx; c = m * cx;
    }
    flags >>= 2;
    if (!(flags & 2)) {
        if (flags & 1) {
            a += ay; b += by; c += cy;
        } else {
            float m = field_801114F8[1][1]; a += m * ay;
            b += m * by; c += m * cy;
        }
    }
    flags >>= 2;
    if (!(flags & 2)) {
        if (flags & 1) {
            a += az; b += bz; c += cz;
        } else {
            float m = field_801114F8[1][2]; a += m * az;
            b += m * bz; c += m * cz;
        }
    }
    flags >>= 2;
    a += field_80111520; b += field_80111520; c += field_80111520;
    p->y = a; q->y = b; r->y = c;

    if (flags & 2) {
        c = a = b = 0.0f;
    } else if (flags & 1) {
        a = ax; b = bx; c = cx;
    } else {
        float m = field_801114F8[2][0]; a = m * ax; b = m * bx; c = m * cx;
    }
    flags >>= 2;
    if (!(flags & 2)) {
        if (flags & 1) {
            a += ay; b += by; c += cy;
        } else {
            float m = field_801114F8[2][1]; a += m * ay;
            b += m * by; c += m * cy;
        }
    }
    flags >>= 2;
    if (!(flags & 2)) {
        if (flags & 1) {
            a += az; b += bz; c += cz;
        } else {
            float m = field_801114F8[2][2]; a += m * az;
            b += m * bz; c += m * cz;
        }
    }
    flags >>= 2;
    a += field_80111524; b += field_80111524; c += field_80111524;
    p->z = a > 1.0f ? a : 1.0f;
    q->z = b > 1.0f ? b : 1.0f;
    r->z = c > 1.0f ? c : 1.0f;
}
