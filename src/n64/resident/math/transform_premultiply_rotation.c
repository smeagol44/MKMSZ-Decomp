#include "matrix_ops.h"

short (*transform_premultiply_rotation(short src[][3], short out[][3]))[3]
{
    Transform tmp;
    int i, j;
    transform_multiply_rotation(src, out, &tmp);
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            out[i][j] = tmp.m[i][j];
    return out;
}
