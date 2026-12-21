#include "transform.h"

typedef unsigned int Word;

/* Each product fits a signed word. The dot product can wrap. */
#define DOT(row, a, b, c) \
    ((int)((Word)((short)(a) * (row)[0]) + (short)(b) * (row)[1] + (short)(c) * (row)[2]) >> 12)

void transform_split_words(Transform *t, int *input, int *output)
{
    int x = input[0];
    short xh = x / 65536;
    int y = input[1];
    short yh = y / 65536;
    int z = input[2];
    short zh = z / 65536;
    int xl, xhi, yl, yhi, zl, zhi;

    /* The low halves are signed independently of the truncated quotients. */
    xl = DOT(t->m[0], x, y, z);
    xhi = DOT(t->m[0], xh, yh, zh);
    yl = DOT(t->m[1], x, y, z);
    yhi = DOT(t->m[1], xh, yh, zh);
    zl = DOT(t->m[2], x, y, z);
    zhi = DOT(t->m[2], xh, yh, zh);

    output[0] = ((Word)xhi << 16) + xl + t->x;
    output[1] = ((Word)yhi << 16) + yl + t->y;
    output[2] = ((Word)zhi << 16) + zl + t->z;
}
