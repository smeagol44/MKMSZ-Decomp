#include "audio_delay.h"

AudioCommand *_saveBuffer(DelayBuffer *buffer, unsigned address, int source, int frames,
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
        PUT_COMMAND(commands, 0x08000000, ((unsigned)source << 16) | ((first * 2) & 0xFFFF));
        PUT_COMMAND(commands, 0x06000000, osVirtualToPhysical((void *)address));
        PUT_COMMAND(commands, 0x08000000, ((unsigned)(source + first * 2) << 16) | ((rest * 2) & 0xFFFF));
        PUT_COMMAND(commands, 0x06000000, osVirtualToPhysical((void *)buffer->start));
        PUT_COMMAND(commands, 0x08000000, (frames * 2) & 0xFFFF);
    } else {
        PUT_COMMAND(commands, 0x08000000, ((unsigned)source << 16) | ((frames * 2) & 0xFFFF));
        PUT_COMMAND(commands, 0x06000000, osVirtualToPhysical((void *)address));
    }
    return commands;
}
