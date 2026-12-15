#include "audio_read.h"
extern void func_8007F258(int, int, int);

void func_8007F1E4(void)
{
    int value;

    func_800846D4(&value, 4);
    func_8007F258(value, 0, 0);
}

void func_8007F218(void)
{
    int value1;
    int value2;

    func_800846D4(&value2, 4);
    func_800846D4(&value1, 4);
    func_8007F258(value1, 1, value2);
}
