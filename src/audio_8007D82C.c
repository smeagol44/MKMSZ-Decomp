#include "audio_dma.h"
extern AudioBlock *field_800BA44C;

AudioDma func_8007D82C(void *context)
{
    /* 800901EC supplies the address of the DMA context slot. The empty
     * test keeps IDO from spilling this otherwise unused argument. */
    if (context) { }
    if (!field_800BA440.ready) {
        field_800BA440.active = 0;
        field_800BA440.free = field_800BA44C;
        field_800BA440.ready = 1;
    }
    return func_8007D658;
}
