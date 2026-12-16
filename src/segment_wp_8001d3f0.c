#include "actors.h"
extern void func_8001D1BC(char *);

void func_8001D3F0(int value, int digits)
{
    char buf[16];
    int i;
    int d, shift;
    if (digits > 10) digits = 10;
    shift = digits * 4 - 4;
    i = 0;
    while (digits--) {
        d = (value >> shift) & 0xF;
        if (d >= 10) buf[i] = d + 'A';
        else buf[i] = d + '0';
        i++;
    }
    buf[i] = 0;
    func_8001D1BC(buf);
}
