#include "projection.h"

void matrix_pack_identity(unsigned *out)
{
    float matrix[4][4];
    MATRIX_IDENTITY(matrix);
    PACK_MATRIX(matrix, out);
}
