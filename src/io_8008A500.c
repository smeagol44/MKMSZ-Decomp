#include "resident_io.h"
extern int func_80092E90(void);
extern unsigned char ai_offset_pending;

int ai_pcm_enqueue(void *samples, unsigned size)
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
    if (func_80092E90())
        return -1;
    IO_WORD(0xA4500000) = func_8008FAC0((void *)address);
    IO_WORD(0xA4500004) = size;
    return 0;
}
