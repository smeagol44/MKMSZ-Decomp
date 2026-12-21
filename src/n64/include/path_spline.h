#ifndef MKMSZ_PATH_SPLINE_H
#define MKMSZ_PATH_SPLINE_H

#include "stage_path.h"

extern union { int flat[16], matrix[4][4]; } field_800B8C80;
extern short field_8009F738;
extern void path_load_catmull_rom_numerator_q13(int *m);
extern void path_weight_columns_q13(int *a, int b[4][4], int *out);
extern void path_dot_q13(int *a, int *b, int *out);

/* Stock duplicates every assignment to the same word at sp+0x60,
 * except when setting up the derivative. */
#define FILL(a, v0, v1, v2, v3) \
    scratch = (a)[0] = (v0); \
    scratch = (a)[1] = (v1); \
    scratch = (a)[2] = (v2); \
    scratch = (a)[3] = (v3)

#define HALVE(a) FILL(a, (a)[0] / 2, (a)[1] / 2, (a)[2] / 2, (a)[3] / 2)
#define POINTS(n, field) \
    FILL(coords, path->points[(n) + 1].field, path->points[(n) + 2].field, \
         path->points[(n) + 3].field, path->points[(n) + 4].field)

#define POSITION(n, out) \
    POINTS(n, x); \
    path_dot_q13(weights, coords, &out##X); \
    POINTS(n, y); \
    path_dot_q13(weights, coords, &out##Y); \
    POINTS(n, z); \
    path_dot_q13(weights, coords, &out##Z); \
    out##X += path->x; \
    out##Y += path->y; \
    out##Z += path->z

#endif
