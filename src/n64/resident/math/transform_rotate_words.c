#include "view_vector.h"

#define WORD(p, n) (*(int *)((byte *)(p) + (n) * sizeof(int)))

void transform_rotate_words(byte *matrix, void *input, void *output)
{
    short *m = (short *)matrix;
    float x, y, z, sum;

    /* Snapshot all components before the first output store. */
    x = WORD(input, 0);
    y = WORD(input, 1);
    z = WORD(input, 2);
    sum = x * m[0];
    sum += y * m[1];
    sum += z * m[2];
    WORD(output, 0) = sum * (1.0f / 4096);

    sum = x * m[3];
    sum += y * m[4];
    sum += z * m[5];
    WORD(output, 1) = sum * (1.0f / 4096);

    sum = x * m[6];
    sum += y * m[7];
    sum += z * m[8];
    WORD(output, 2) = sum * (1.0f / 4096);
}
