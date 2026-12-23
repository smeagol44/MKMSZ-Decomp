#include "resident_io.h"

extern char field_800B4140[], field_800B4144[];

int __osSiRawWriteIo(unsigned address, unsigned value)
{
    if (address & 3)
        libultra_assert(field_800B4140, field_800B4144, 52);
    if (__osSiDeviceBusy())
        return -1;
    IO_WORD(address | UNCACHED) = value;
    return 0;
}
