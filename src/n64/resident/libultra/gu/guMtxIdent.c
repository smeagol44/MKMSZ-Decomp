#include "projection.h"

void guMtxIdent(unsigned *out)
{
    float matrix[4][4];
    MATRIX_IDENTITY(matrix);
    PACK_MATRIX(matrix, out);
}
