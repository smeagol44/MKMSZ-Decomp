#include "pad_pif.h"

void __osPackRequestData(PadByte command)
{
    int i;
    PadStatus *cursor;
    PadStatus query;

    for (i = 15; i >= 0; i--)
        pad_pif.words[i] = 0;
    pad_pif.words[15] = 1;
    cursor = pad_pif.queries;
    query.dummy = 0xFF;
    query.outgoing = 1;
    query.incoming = 3;
    query.command = command;
    query.low = 255;
    query.high = 255;
    query.status = 255;
    query.pad = 255;
    for (i = 0; i < pad_channel_count; i++) {
        *cursor = query;
        cursor++;
    }
    cursor->dummy = 0xFE;
}
