#include "audio_read.h"
extern void func_80083048(int, int, byte, byte);

void func_80082FE8(void)
{
    int value1;
    int value2;
    byte value3;
    byte value4;

    func_800846D4(&value1, 4);
    func_800846D4(&value2, 4);
    func_800846D4(&value3, 1);
    func_800846D4(&value4, 1);
    func_80083048(value1, value2, value3, value4);
}
