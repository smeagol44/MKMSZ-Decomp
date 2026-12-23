#include "pad_pif.h"

int osContStartReadData(Queue *queue)
{
    int i, result;
    unsigned empty;

    __osSiGetAccess();
    if (pad_command != 1) {
        __osPackReadData();
        __osSiRawStartDma(1, &pad_pif);
        osRecvMesg(queue, 0, 1);
    }
    /* The read buffer is filled word by word, not byte by byte. */
    empty = 255;
    for (i = 15; i >= 0; i--)
        pad_pif.words[i] = empty;
    pad_pif.words[15] = 0;
    result = __osSiRawStartDma(0, &pad_pif);
    pad_command = 1;
    __osSiRelAccess();
    return result;
}
