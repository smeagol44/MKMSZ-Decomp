#include "matrix_ops.h"

/* Callers set a2 as well, but this implementation never reads it. */
void transform_current_point(short *in, int *out, int *unused)
{
    float x = in[0];
    float y = in[1];
    float z = in[2];
    out[0] = field_801114F8[0][0] * x + field_801114F8[0][1] * y + field_801114F8[0][2] * z + field_8011151C;
    out[1] = field_801114F8[1][0] * x + field_801114F8[1][1] * y + field_801114F8[1][2] * z + field_80111520;
    out[2] = field_801114F8[2][0] * x + field_801114F8[2][1] * y + field_801114F8[2][2] * z + field_80111524;
}
