#include "actors.h"
extern int func_80037944(int);
void func_80037848(int *v, int *out) {
    int len = v[0] * v[0] + v[1] * v[1];
    if (len == 0 || (len = func_80037944(len)) == 0) {
        len = 1;
    }
    out[0] = (v[0] << 17) / len;
    out[1] = (v[1] << 17) / len;
    out[2] = 0;
}
