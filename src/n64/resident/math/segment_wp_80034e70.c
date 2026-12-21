#include "matrix_ops.h"
#include "actors.h"
void normal_from_three_points(int *a, int *b, int *c, short *out)
{
    int v[3];
    int u[3];
    int n[3];

    u[0] = b[0] - a[0];
    u[1] = b[1] - a[1];
    u[2] = b[2] - a[2];
    v[0] = c[0] - b[0];
    v[1] = c[1] - b[1];
    v[2] = c[2] - b[2];
    n[0] = v[1] * u[2] - v[2] * u[1];
    n[1] = v[2] * u[0] - v[0] * u[2];
    n[2] = v[0] * u[1] - v[1] * u[0];
    vector_normalize_q12_short(n, out);
}
