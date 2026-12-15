#include "audio_read.h"
extern void func_8007FADC(byte);

void func_8007FAAC(void)
{
    byte value;

    func_800846D4(&value, 1);
    func_8007FADC(value);
}
