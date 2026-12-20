#include "resident_io.h"

extern char field_800B4174[], field_800B4178[];

int pi_read_device_word(PiDevicePrefix *device, unsigned offset, unsigned *out)
{
    if (!out)
        library_diagnostic_stub(field_800B4174, field_800B4178, 41);
    while (PI_STATUS & 3)
        ;
    *out = IO_WORD((device->base | offset) | UNCACHED);
    return 0;
}
