#include "audio_delay.h"

AudioCommand *_loadBuffer(DelayBuffer *buffer, unsigned address, int dest, int frames,
                           AudioCommand *cursor)
{
    AudioCommand *commands = cursor;
    unsigned end = buffer->start + buffer->length * 2;
    int first, rest;

    if (address < buffer->start)
        address += buffer->length * 2;
    if (address + frames * 2 > end) {
        first = (int)(end - address) >> 1;
        rest = (int)(address + frames * 2 - end) >> 1;
        PUT_COMMAND(commands, 0x08000000 | (dest & 0xFFFF), (first * 2) & 0xFFFF);
        PUT_COMMAND(commands, 0x04000000, osVirtualToPhysical((void *)address));
        PUT_COMMAND(commands, 0x08000000 | ((dest + first * 2) & 0xFFFF), (rest * 2) & 0xFFFF);
        PUT_COMMAND(commands, 0x04000000, osVirtualToPhysical((void *)buffer->start));
    } else {
        PUT_COMMAND(commands, 0x08000000 | (dest & 0xFFFF), (frames * 2) & 0xFFFF);
        PUT_COMMAND(commands, 0x04000000, osVirtualToPhysical((void *)address));
    }
    PUT_COMMAND(commands, 0x08000000, (frames * 2) & 0xFFFF);
    return commands;
}
