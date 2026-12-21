#include "transform.h"
#include "matrix_ops.h"

void transform_copy_current(Transform *out)
{
    int i, j;
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            out->m[i][j] = field_802C1768.m[i][j];
    out->x = field_802C1768.x;
    out->y = field_802C1768.y;
    out->z = field_802C1768.z;
}

/* Apply a per-axis Q12 scale. Translation is left intact. */
Transform *transform_scale_columns(Transform *matrix, int *scale)
{
    int i;
    for (i = 0; i < 3; i++) {
        matrix->m[i][0] = (matrix->m[i][0] * scale[0]) >> Q12_SHIFT;
        matrix->m[i][1] = (matrix->m[i][1] * scale[1]) >> Q12_SHIFT;
        matrix->m[i][2] = (matrix->m[i][2] * scale[2]) >> Q12_SHIFT;
    }
    return matrix;
}
