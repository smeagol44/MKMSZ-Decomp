#include "transform.h"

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
