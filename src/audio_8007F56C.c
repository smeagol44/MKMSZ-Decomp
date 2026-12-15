extern void func_8007F458(int, int);
extern void func_8007F5E4(int, int);
#include "audio_read.h"

void func_8007F56C(int arg0)
{
    func_8007F458(1, arg0);
}

void func_8007F590(void)
{
    func_8007F5E4(0, 0);
}

void func_8007F5B4(void)
{
    int value;

    func_800846D4(&value, 4);
    func_8007F5E4(1, value);
}
