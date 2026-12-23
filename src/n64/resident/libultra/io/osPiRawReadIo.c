#include "resident_io.h"

extern volatile unsigned field_80000308;
extern char field_800B4164[], field_800B4168[];

int osPiRawReadIo(unsigned offset, unsigned *out)
{
    if (!out)
        libultra_assert(field_800B4164, field_800B4168, 61);
    while (PI_STATUS & 3)
        ;
    *out = IO_WORD((field_80000308 | offset) | UNCACHED);
    return 0;
}
