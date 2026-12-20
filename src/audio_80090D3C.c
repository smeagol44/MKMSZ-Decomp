#include "audio_filter.h"

AudioCommand *synth_decode_chunk(AudioCommand *commands, SampleFilter *filter, int frames,
                                 int bytes, short dest, int src, int flags)
{
    int align, adjustment;
    short offset = src;
    if (bytes > 0) {
        unsigned data = filter->dma(filter->address, bytes, filter->context);
        align = data & 7;
        bytes += align;
        /* Advance to the next eight bytes even when already aligned. */
        adjustment = (bytes & 7) - 8;
        PUT_COMMAND(commands, 0x08000000 | (src & 0xFFFF),
            (bytes - adjustment) & 0xFFFF);
        PUT_COMMAND(commands, 0x04000000, data - align);
    } else {
        align = 0;
    }
    if (flags & 2) {
        PUT_COMMAND(commands, 0x0F000000, (unsigned)filter->loopState & 0x1FFFFFFF);
    }
    PUT_COMMAND(commands, 0x08000000 | ((offset + align) & 0xFFFF),
        ((unsigned)dest << 16) | ((frames * 2) & 0xFFFF));
    PUT_COMMAND(commands, 0x01000000 | ((flags & 0xFF) << 16),
        (unsigned)filter->decodeState & 0x1FFFFFFF);
    filter->decodeFlags = 0;
    return commands;
}
