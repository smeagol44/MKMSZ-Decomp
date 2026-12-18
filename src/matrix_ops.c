#include "matrix_ops.h"

extern int func_800713E8(int), func_8007133C(int);
extern float field_802C1A08;

/* Read all of the right matrix first, then each left row before storing.
 * The output may alias an input. Only the nine Q12 coefficients change. */
Transform *func_80070A28(short left[][3], short right[][3], Transform *out)
{
    float b[3][3];
    int i, j;

    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            b[i][j] = right[i][j];

    for (i = 0; i < 3; i++) {
        float x = left[i][0];
        float y = left[i][1];
        float z = left[i][2];
        for (j = 0; j < 3; j++) {
            float value = x * b[0][j] + y * b[1][j] + z * b[2][j];
            out->m[i][j] = (int)value >> 12;
        }
    }
    return out;
}

Transform *func_80070BA8(Transform *out, int *v)
{
    out->x = v[0];
    out->y = v[1];
    out->z = v[2];
    return out;
}

Transform *func_80070BC8(int angle, Transform *out)
{
    Transform z;
    int c = func_800713E8(angle);
    int s = func_8007133C(angle);

    z.m[0][0] = c;
    z.m[0][1] = -s;
    z.m[0][2] = 0;
    z.m[1][0] = s;
    z.m[1][1] = c;
    z.m[1][2] = 0;
    z.m[2][0] = 0;
    z.m[2][1] = 0;
    z.m[2][2] = 4096;
    func_80070B30(z.m, out->m);
    return out;
}

/* X, Y, Z composition, in that order. */
Transform *func_80070C44(short *angles, Transform *out)
{
    Transform x, y, z, tmp;
    short cx = func_800713E8(angles[0]);
    short sx = func_8007133C(angles[0]);
    short cy = func_800713E8(angles[1]);
    short sy = func_8007133C(angles[1]);
    short cz = func_800713E8(angles[2]);
    short sz = func_8007133C(angles[2]);

    x.m[0][0] = 4096;
    x.m[0][1] = 0;
    x.m[0][2] = 0;
    x.m[1][0] = 0;
    x.m[1][1] = cx;
    x.m[1][2] = -sx;
    x.m[2][0] = 0;
    x.m[2][1] = sx;
    x.m[2][2] = cx;

    y.m[0][0] = cy;
    y.m[0][1] = 0;
    y.m[0][2] = sy;
    y.m[1][0] = 0;
    y.m[1][1] = 4096;
    y.m[1][2] = 0;
    y.m[2][0] = -sy;
    y.m[2][1] = 0;
    y.m[2][2] = cy;

    z.m[0][0] = cz;
    z.m[0][1] = -sz;
    z.m[0][2] = 0;
    z.m[1][0] = sz;
    z.m[1][1] = cz;
    z.m[1][2] = 0;
    z.m[2][0] = 0;
    z.m[2][1] = 0;
    z.m[2][2] = 4096;

    func_80070A28(x.m, y.m, &tmp);
    func_80070A28(tmp.m, z.m, out);
    return out;
}

/* The other constructor composes Y before X. */
Transform *func_80070D88(short *angles, Transform *out)
{
    Transform y, x, z, tmp;
    short cx = func_800713E8(angles[0]);
    short sx = func_8007133C(angles[0]);
    short cy = func_800713E8(angles[1]);
    short sy = func_8007133C(angles[1]);
    short cz = func_800713E8(angles[2]);
    short sz = func_8007133C(angles[2]);

    y.m[0][0] = cy;
    y.m[0][1] = 0;
    y.m[0][2] = sy;
    y.m[1][0] = 0;
    y.m[1][1] = 4096;
    y.m[1][2] = 0;
    y.m[2][0] = -sy;
    y.m[2][1] = 0;
    y.m[2][2] = cy;

    x.m[0][0] = 4096;
    x.m[0][1] = 0;
    x.m[0][2] = 0;
    x.m[1][0] = 0;
    x.m[1][1] = cx;
    x.m[1][2] = -sx;
    x.m[2][0] = 0;
    x.m[2][1] = sx;
    x.m[2][2] = cx;

    z.m[0][0] = cz;
    z.m[0][1] = -sz;
    z.m[0][2] = 0;
    z.m[1][0] = sz;
    z.m[1][1] = cz;
    z.m[1][2] = 0;
    z.m[2][0] = 0;
    z.m[2][1] = 0;
    z.m[2][2] = 4096;

    func_80070A28(y.m, x.m, &tmp);
    func_80070A28(tmp.m, z.m, out);
    return out;
}

/* The fourth argument receives the near-plane flag. The third is ignored. */
int func_80070FD0(short *in, unsigned *out, int *unused, int *clipped)
{
    int v[3];
    float scale;
    unsigned x, y;

    func_80070ECC(in, v, clipped);
    *clipped = 0;
    if (v[2] <= 0) {
        v[2] = 1;
        *clipped = 1;
    }
    scale = field_802C1A08 / (float)v[2];
    x = (int)(v[0] * scale) + 160u;
    y = (int)(v[1] * scale) + 120u;
    *out = (x & 0xFFFF) | (y << 16);
    return v[2] >> 2;
}
