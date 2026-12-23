#include "resident_io.h"

extern char field_800B4120[], field_800B4124[];

int __osSpRawStartDma(int direction, unsigned address, void *buffer, unsigned size)
{
    if (address & 7)
        libultra_assert(field_800B4120, field_800B4124, 58);
    if ((unsigned)buffer & 7)
        libultra_assert(field_800B4120, field_800B4124, 59);
    if (size & 7)
        libultra_assert(field_800B4120, field_800B4124, 60);
    if (__osSpDeviceBusy())
        return -1;
    IO_WORD(0xA4040000) = address;
    IO_WORD(0xA4040004) = osVirtualToPhysical(buffer);
    if (!direction)
        IO_WORD(0xA404000C) = size - 1;
    else
        IO_WORD(0xA4040008) = size - 1;
    return 0;
}
