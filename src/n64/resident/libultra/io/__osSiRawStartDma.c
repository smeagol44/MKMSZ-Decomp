#include "resident_io.h"

extern char field_800B4154[], field_800B4158[];

int __osSiRawStartDma(int direction, void *buffer)
{
    if ((unsigned)buffer & 3)
        libultra_assert(field_800B4154, field_800B4158, 55);
    if (__osSiDeviceBusy())
        return -1;
    if (direction == 1)
        osWritebackDCache(buffer, 64);
    IO_WORD(0xA4800000) = osVirtualToPhysical(buffer);
    if (!direction)
        IO_WORD(0xA4800004) = 0x1FC007C0;
    else
        IO_WORD(0xA4800010) = 0x1FC007C0;
    if (direction == 0)
        osInvalDCache(buffer, 64);
    return 0;
}
