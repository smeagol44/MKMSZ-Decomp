#include "matrix_ops.h"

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
