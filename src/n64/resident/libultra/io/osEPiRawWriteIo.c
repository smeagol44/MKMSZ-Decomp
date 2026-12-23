#include "resident_io.h"

int osEPiRawWriteIo(PiDevicePrefix *device, unsigned offset, unsigned value)
{
    while (PI_STATUS & 3)
        ;
    IO_WORD((device->base | offset) | UNCACHED) = value;
    return 0;
}
