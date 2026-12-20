#include "resident_io.h"

int pi_write_device_word(PiDevicePrefix *device, unsigned offset, unsigned value)
{
    while (PI_STATUS & 3)
        ;
    IO_WORD((device->base | offset) | UNCACHED) = value;
    return 0;
}
