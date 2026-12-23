#include "resident_io.h"

extern char field_800B4130[], field_800B4134[];

int __osSiRawReadIo(unsigned address, unsigned *out)
{
    if (address & 3)
        libultra_assert(field_800B4130, field_800B4134, 51);
    if (!out)
        libultra_assert(field_800B4130, field_800B4134, 52);
    if (__osSiDeviceBusy())
        return -1;
    *out = IO_WORD(address | UNCACHED);
    return 0;
}
