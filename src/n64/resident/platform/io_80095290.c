#include "resident_io.h"

extern char field_800B4174[], field_800B4178[];

int osEPiRawReadIo(PiDevicePrefix *device, unsigned offset, unsigned *out)
{
    if (!out)
        libultra_assert(field_800B4174, field_800B4178, 41);
    while (PI_STATUS & 3)
        ;
    *out = IO_WORD((device->base | offset) | UNCACHED);
    return 0;
}
