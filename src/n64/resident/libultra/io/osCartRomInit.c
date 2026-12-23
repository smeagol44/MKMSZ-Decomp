#include "pi_device.h"

extern PiDevice CartRomHandle;
extern int osPiRawReadIo(unsigned offset, unsigned *out);

/* Describe the cartridge with the timing word at the start of its header
 * and put it on the device list. Later calls only return it. */
PiDevice *osCartRomInit(void)
{
    unsigned timing = 0;
    unsigned saved;

    if (CartRomHandle.base == 0xB0000000)
        return &CartRomHandle;
    CartRomHandle.type = 0;
    CartRomHandle.base = 0xB0000000;
    osPiRawReadIo(0, &timing);
    CartRomHandle.latency = timing;
    CartRomHandle.pulse = timing >> 8;
    CartRomHandle.page = timing >> 16 & 0xF;
    CartRomHandle.release = timing >> 20 & 0xF;
    CartRomHandle.domain = 0;
    bzero(&CartRomHandle.transfer, sizeof(CartRomHandle.transfer));
    saved = __osDisableInt();
    CartRomHandle.next = __osPiTable;
    __osPiTable = &CartRomHandle;
    __osRestoreInt(saved);
    return &CartRomHandle;
}
