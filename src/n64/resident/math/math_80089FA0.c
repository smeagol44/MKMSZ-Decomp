#include "projection.h"

void matrix_pack_fixed(float (*matrix)[4], unsigned *out)
{
    PACK_MATRIX(matrix, out);
}
