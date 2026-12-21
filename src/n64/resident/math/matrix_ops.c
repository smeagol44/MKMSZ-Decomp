#include "matrix_ops.h"

extern int angle_cosine_q12(int), angle_sine_q12_alt(int);
extern float field_802C1A08;

/* Read all of the right matrix first, then each left row before storing.
 * The output may alias an input. Only the nine Q12 coefficients change. */
Transform *transform_multiply_rotation(short left[][3], short right[][3], Transform *out)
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
            out->m[i][j] = (int)value >> Q12_SHIFT;
        }
    }
    return out;
}

Transform *transform_set_translation(Transform *out, int *v)
{
    out->x = v[0];
    out->y = v[1];
    out->z = v[2];
    return out;
}

Transform *transform_premultiply_z(int angle, Transform *out)
{
    Transform z;
    int c = angle_cosine_q12(angle);
    int s = angle_sine_q12_alt(angle);

    z.m[0][0] = c;
    z.m[0][1] = -s;
    z.m[0][2] = 0;
    z.m[1][0] = s;
    z.m[1][1] = c;
    z.m[1][2] = 0;
    z.m[2][0] = 0;
    z.m[2][1] = 0;
    z.m[2][2] = Q12_ONE;
    transform_premultiply_rotation(z.m, out->m);
    return out;
}

/* X, Y, Z composition, in that order. */
Transform *transform_rotation_xyz(short *angles, Transform *out)
{
    Transform x, y, z, tmp;
    short cx = angle_cosine_q12(angles[0]);
    short sx = angle_sine_q12_alt(angles[0]);
    short cy = angle_cosine_q12(angles[1]);
    short sy = angle_sine_q12_alt(angles[1]);
    short cz = angle_cosine_q12(angles[2]);
    short sz = angle_sine_q12_alt(angles[2]);

    x.m[0][0] = Q12_ONE;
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
    y.m[1][1] = Q12_ONE;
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
    z.m[2][2] = Q12_ONE;

    transform_multiply_rotation(x.m, y.m, &tmp);
    transform_multiply_rotation(tmp.m, z.m, out);
    return out;
}

/* The other constructor composes Y before X. */
Transform *transform_rotation_yxz(short *angles, Transform *out)
{
    Transform y, x, z, tmp;
    short cx = angle_cosine_q12(angles[0]);
    short sx = angle_sine_q12_alt(angles[0]);
    short cy = angle_cosine_q12(angles[1]);
    short sy = angle_sine_q12_alt(angles[1]);
    short cz = angle_cosine_q12(angles[2]);
    short sz = angle_sine_q12_alt(angles[2]);

    y.m[0][0] = cy;
    y.m[0][1] = 0;
    y.m[0][2] = sy;
    y.m[1][0] = 0;
    y.m[1][1] = Q12_ONE;
    y.m[1][2] = 0;
    y.m[2][0] = -sy;
    y.m[2][1] = 0;
    y.m[2][2] = cy;

    x.m[0][0] = Q12_ONE;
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
    z.m[2][2] = Q12_ONE;

    transform_multiply_rotation(y.m, x.m, &tmp);
    transform_multiply_rotation(tmp.m, z.m, out);
    return out;
}

/* The fourth argument receives the near-plane flag. The third is ignored. */
int view_project_packed_point(short *in, unsigned *out, int *unused, int *clipped)
{
    int view[3];
    float scale;
    unsigned x, y;

    transform_current_point(in, view, clipped);
    *clipped = 0;
    if (view[2] <= 0) {
        view[2] = 1;
        *clipped = 1;
    }
    scale = field_802C1A08 / (float)view[2];
    x = (int)(view[0] * scale) + 160u;
    y = (int)(view[1] * scale) + 120u;
    *out = (x & 0xFFFF) | (y << 16);
    return view[2] >> 2;
}
