#include "resident_io.h"
extern int __osAiDeviceBusy(void);
extern unsigned char ai_offset_pending;

int osAiSetNextBuffer(void *samples, unsigned size)
{
    unsigned address = (unsigned)samples;
    /* The old flag biases this transfer. Compute its replacement from the
     * original pointer and length, even if the FIFO then rejects the write. */
    if (ai_offset_pending)
        address -= 0x2000;
    if ((((unsigned)samples + size) & 0x3FFF) == 0x2000)
        ai_offset_pending = 1;
    else
        ai_offset_pending = 0;
    if (__osAiDeviceBusy())
        return -1;
    IO_WORD(0xA4500000) = osVirtualToPhysical((void *)address);
    IO_WORD(0xA4500004) = size;
    return 0;
}
