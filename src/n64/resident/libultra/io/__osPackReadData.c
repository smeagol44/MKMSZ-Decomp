#include "pad_pif.h"

void __osPackReadData(void)
{
    int i;
    PadRead *cursor = __osContPifRam.reads;
    PadRead poll;

    for (i = 15; i >= 0; i--)
        __osContPifRam.words[i] = 0;
    __osContPifRam.words[15] = 1;
    poll.dummy = 0xFF;
    poll.outgoing = 1;
    poll.incoming = 4;
    poll.command = 1;
    poll.buttons = 0xFFFF;
    poll.stickX = -1;
    poll.stickY = -1;
    for (i = 0; i < __osMaxControllers; i++) {
        *cursor = poll;
        cursor++;
    }
    cursor->dummy = 0xFE;
}
