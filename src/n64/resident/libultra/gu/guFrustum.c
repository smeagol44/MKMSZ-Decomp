#include "projection.h"

void guFrustum(unsigned *out, float left, float right, float bottom, float top,
                          float near, float far, float scale)
{
    float scratch[4][4];
    float (*matrix)[4] = scratch;

    MATRIX_FRUSTUM(matrix, left, right, bottom, top, near, far, scale);
    guMtxF2L(scratch, out);
}
