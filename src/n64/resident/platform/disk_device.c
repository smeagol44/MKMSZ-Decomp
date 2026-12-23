#include "pi_device.h"

extern PiDevice LeoDiskHandle;

/* Describe the disk drive, set the timing of its bus domain and put it on
 * the device list. */
PiDevice *osLeoDiskInit(void)
{
    unsigned saved;

    LeoDiskHandle.type = PI_DEVICE_DISK;
    LeoDiskHandle.base = 0xA5000000;
    LeoDiskHandle.latency = 3;
    LeoDiskHandle.pulse = 6;
    LeoDiskHandle.page = 6;
    LeoDiskHandle.release = 2;
    LeoDiskHandle.domain = 1;
    PI_WORD(0xA4600024) = LeoDiskHandle.latency;
    PI_WORD(0xA4600028) = LeoDiskHandle.pulse;
    PI_WORD(0xA460002C) = LeoDiskHandle.page;
    PI_WORD(0xA4600030) = LeoDiskHandle.release;
    bzero(&LeoDiskHandle.transfer, sizeof(LeoDiskHandle.transfer));
    saved = __osDisableInt();
    LeoDiskHandle.next = __osPiTable;
    __osPiTable = &LeoDiskHandle;
    __osDiskHandle = &LeoDiskHandle;
    __osRestoreInt(saved);
    return &LeoDiskHandle;
}
