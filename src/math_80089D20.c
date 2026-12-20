#include "projection.h"

void matrix_frustum_f32(float (*matrix)[4], float left, float right, float bottom, float top,
                        float near, float far, float scale)
{
    MATRIX_FRUSTUM(matrix, left, right, bottom, top, near, far, scale);
}
