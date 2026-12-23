#include "pi_device.h"

/* Reset the drive's transfer sequencer and hand the interrupt line back
 * to the parallel interface. */
void __osLeoAbnormalResume(void)
{
    unsigned status;
    DiskTransfer *transfer = &__osDiskHandle->transfer;

    while (status = PI_WORD(PI_STATUS), status & 3)
        ;
    PI_WORD(DISK_CONTROL) = transfer->control | 0x10000000;
    while (status = PI_WORD(PI_STATUS), status & 3)
        ;
    PI_WORD(DISK_CONTROL) = transfer->control;
    __osLeoResume();
    PI_WORD(PI_STATUS) = 2;
    __OSGlobalIntMask |= 0x100401;
}
