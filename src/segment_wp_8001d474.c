#include "actors.h"
extern void func_8001CA88(char *, int, int, int, int, int, int);
extern int field_800ED930, field_802ECD98, field_802C0FEC;

void func_8001D474(int value, int digits, int a2, int a3)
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
    func_8001CA88(buf, field_800ED930, field_802ECD98, field_802C0FEC, a3, a2 + 10, 0);
}
