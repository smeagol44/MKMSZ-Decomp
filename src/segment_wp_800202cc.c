#include "actors.h"

byte *func_8008E854(byte *dst, const byte *src, u32 count);

void func_800202CC(byte *dst, byte *src, u32 count)
{
    int *d;
    int *s;
    int n;
    int a, b, c, e;

    if ((count & 3) || ((u32)dst & 3) || ((u32)src & 3)) {
        func_8008E854(dst, src, count);
        return;
    }
    d = (int *)dst;
    s = (int *)src;
    n = count >> 2;
    while (n >= 4) {
        a = s[0];
        b = s[1];
        c = s[2];
        e = s[3];
        d[0] = a;
        d[1] = b;
        d[2] = c;
        d[3] = e;
        s += 4;
        d += 4;
        n -= 4;
    }
    while (n > 0) {
        *d++ = *s++;
        n--;
    }
}
