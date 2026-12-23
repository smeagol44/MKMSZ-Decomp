#include "pad_pif.h"

int osContStartReadData(Queue *queue)
{
    int i, result;
    unsigned empty;

    __osSiGetAccess();
    if (__osContLastCmd != 1) {
        __osPackReadData();
        __osSiRawStartDma(1, &__osContPifRam);
        osRecvMesg(queue, 0, 1);
    }
    /* The read buffer is filled word by word, not byte by byte. */
    empty = 255;
    for (i = 15; i >= 0; i--)
        __osContPifRam.words[i] = empty;
    __osContPifRam.words[15] = 0;
    result = __osSiRawStartDma(0, &__osContPifRam);
    __osContLastCmd = 1;
    __osSiRelAccess();
    return result;
}
