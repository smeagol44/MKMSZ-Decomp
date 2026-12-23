#include "pad_pif.h"

void __osPackReadData(void)
{
    int i;
    PadRead *cursor = pad_pif.reads;
    PadRead poll;

    for (i = 15; i >= 0; i--)
        pad_pif.words[i] = 0;
    pad_pif.words[15] = 1;
    poll.dummy = 0xFF;
    poll.outgoing = 1;
    poll.incoming = 4;
    poll.command = 1;
    poll.buttons = 0xFFFF;
    poll.stickX = -1;
    poll.stickY = -1;
    for (i = 0; i < pad_channel_count; i++) {
        *cursor = poll;
        cursor++;
    }
    cursor->dummy = 0xFE;
}
