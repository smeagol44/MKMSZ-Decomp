#include "audio_read.h"
extern void func_80081204(int, int, int);

void func_80081190(void)
{
    int value;

    func_800846D4(&value, 4);
    func_80081204(value, 0, 0);
}

void func_800811C4(void)
{
    int value1;
    int value2;

    func_800846D4(&value2, 4);
    func_800846D4(&value1, 4);
    func_80081204(value1, 1, value2);
}
