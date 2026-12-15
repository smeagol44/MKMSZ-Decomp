#include "audio_read.h"
extern void func_800800D8(int, int);

void func_80080098(void)
{
    int value1;
    int value2;

    func_800846D4(&value1, 4);
    func_800846D4(&value2, 4);
    func_800800D8(value1, value2);
}
