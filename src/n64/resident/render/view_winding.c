#include "view_point.h"
extern float field_802C1A08;

/* Positive projected area passes. Input depths already have the near clamp. */
int view_winding_test(ViewPoint *a, ViewPoint *b, ViewPoint *c)
{
    register float x1 __asm__("$f8");
    float scale, y1, x2, y2, x3, y3;
    float z = a->z;
    scale = field_802C1A08 / z;
    x1 = a->x;
    x1 *= scale;
    y1 = a->y;
    y1 *= scale;
    scale = field_802C1A08 / b->z;
    x2 = b->x;
    x2 *= scale;
    y2 = b->y;
    y2 *= scale;
    scale = field_802C1A08 / c->z;
    y3 = c->y;
    y3 *= scale;
    x3 = c->x;
    x2 -= x1;
    x3 *= scale;
    y3 -= y1;
    y2 -= y1;
    x2 *= y3;
    x3 -= x1;
    y2 *= x3;
    return x2 - y2 <= 0.0f;
}
