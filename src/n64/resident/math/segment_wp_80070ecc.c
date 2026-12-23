#include "matrix_ops.h"

/* Callers set a2 as well, but this implementation never reads it. */
void transform_current_point(short *in, int *out, int *unused)
{
    float x = in[0];
    float y = in[1];
    float z = in[2];
    out[0] = installed_rotation[0][0] * x + installed_rotation[0][1] * y + installed_rotation[0][2] * z + installed_translation_x;
    out[1] = installed_rotation[1][0] * x + installed_rotation[1][1] * y + installed_rotation[1][2] * z + installed_translation_y;
    out[2] = installed_rotation[2][0] * x + installed_rotation[2][1] * y + installed_rotation[2][2] * z + installed_translation_z;
}
