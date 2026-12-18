#include "matrix_ops.h"

extern float sqrtf(float);

/* Stock leaves the destination untouched for a zero-length vector. */
int func_80070828(int *in, short *out)
{
    float x = in[0];
    float y = in[1];
    float z = in[2];
    float length = sqrtf(x * x + y * y + z * z);
    if (length != 0.0f) {
        float scale = 4096.0f / length;
        out[0] = x * scale;
        out[1] = y * scale;
        out[2] = z * scale;
    }
    return 0;
}
