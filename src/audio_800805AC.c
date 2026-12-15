#include "audio_read.h"
extern void func_800805EC(int, int);

void func_800805AC(void)
{
    int value1;
    int value2;

    func_800846D4(&value1, 4);
    func_800846D4(&value2, 4);
    func_800805EC(value1, value2);
}
