#include "matrix_ops.h"

short (*func_80070B30(short src[][3], short out[][3]))[3]
{
    Transform tmp;
    int i, j;
    func_80070A28(src, out, &tmp);
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            out[i][j] = tmp.m[i][j];
    return out;
}
