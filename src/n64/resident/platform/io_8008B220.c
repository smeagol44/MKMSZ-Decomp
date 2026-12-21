#include "pad_pif.h"

int pad_begin_read(Queue *queue)
{
    int i, result;
    unsigned empty;

    si_acquire_access();
    if (pad_command != 1) {
        pad_pack_read();
        si_begin_transfer(1, &pad_pif);
        osRecvMesg(queue, 0, 1);
    }
    /* The read buffer is filled word by word, not byte by byte. */
    empty = 255;
    for (i = 15; i >= 0; i--)
        pad_pif.words[i] = empty;
    pad_pif.words[15] = 0;
    result = si_begin_transfer(0, &pad_pif);
    pad_command = 1;
    si_release_access();
    return result;
}
