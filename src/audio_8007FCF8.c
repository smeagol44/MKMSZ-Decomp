#include "audio_read.h"
extern void func_8007FD28(byte);

void func_8007FCF8(void)
{
    byte value;

    func_800846D4(&value, 1);
    func_8007FD28(value);
}
