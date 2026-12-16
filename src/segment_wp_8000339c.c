#include "actors.h"
void func_8000339C(byte *src, byte **out)
{
    byte v;
    int n;
    byte *p;
    byte *dst;
    int len;

    p = src + 4;
    dst = *out;
    len = src[0];
    len += src[1] << 8;
    len += src[2] << 16;
    len -= 4;
    while (len > 0) {
        n = (signed char)*p++;
        if (n < 0) {
            v = *p++;
            len -= 2;
            do {
                *dst++ = v;
                n++;
            } while (n <= 0);
        } else {
            len -= n + 2;
            do {
                *dst++ = *p++;
                n--;
            } while (n >= 0);
        }
    }
    *out = dst;
}
