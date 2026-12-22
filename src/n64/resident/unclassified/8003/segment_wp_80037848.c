#include "actors.h"
extern int vector_length_estimate(int);
void vector_normalize_xy(int *v, int *out) {
    int len = v[0] * v[0] + v[1] * v[1];
    if (len == 0 || (len = vector_length_estimate(len)) == 0) {
        len = 1;
    }
    out[0] = (v[0] << 17) / len;
    out[1] = (v[1] << 17) / len;
    out[2] = 0;
}
