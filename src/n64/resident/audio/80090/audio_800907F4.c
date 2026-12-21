#include "audio_filter.h"
#include "sequence.h"

AudioCommand *synth_pull_pcm(void *storage, short *offset, int frames, unsigned sample,
                             AudioCommand *cursor)
{
    AudioCommand *commands = cursor;
    SampleFilter *filter = storage;
    int count, bytes, align, dest, pad, excess;
    unsigned data;

    if (!frames)
        return commands;
    if (frames + filter->position > filter->end && filter->loops) {
        count = filter->end - filter->position;
        bytes = count * 2;
        if (count > 0) {
            data = filter->dma(filter->address, bytes, filter->context);
            align = data & 7;
            bytes += align;
            {
                int target = *offset & 0xFFFF;
                int adjustment = (bytes & 7) - 8;
                PUT_COMMAND(commands, 0x08000000 | target, (bytes - adjustment) & 0xFFFF);
                PUT_COMMAND(commands, 0x04000000, data - align);
            }
        } else {
            align = 0;
        }
        *offset += align;
        filter->address = filter->wave->address + filter->start * 2;
        filter->position = filter->start;
        dest = *offset;
        /* Only finite, nonzero loop counts are decremented. */
        while (count < frames) {
            dest += count * 2;
            frames -= count;
            if (filter->loops != ~0u && filter->loops)
                filter->loops--;
            count = frames < filter->end - filter->start ? frames : filter->end - filter->start;
            bytes = count * 2;
            data = filter->dma(filter->address, bytes, filter->context);
            align = data & 7;
            bytes += align;
            pad = (dest & 7) ? 8 - (dest & 7) : 0;
            {
                int adjustment = (bytes & 7) - 8;
                PUT_COMMAND(commands, 0x08000000 | ((dest + pad) & 0xFFFF), (bytes - adjustment) & 0xFFFF);
                PUT_COMMAND(commands, 0x04000000, data - align);
            }
            if (align || pad) {
                PUT_COMMAND(commands, 0x0A000000 | ((dest + align + pad) & 0xFFFFFF),
                    ((unsigned)dest << 16) | ((count * 2) & 0xFFFF));
            }
        }
        filter->position += frames;
        filter->address += frames * 2;
        return commands;
    } else {
        bytes = frames * 2;
        /* A request past the wave end advances through silence. */
        excess = filter->address + bytes - (filter->wave->address + filter->wave->length);
        if (excess < 0)
            excess = 0;
        if (excess > bytes)
            excess = bytes;
        if (excess < bytes) {
            bytes -= excess;
            if (frames > 0) {
                data = filter->dma(filter->address, bytes, filter->context);
                align = data & 7;
                bytes += align;
                {
                    int target = *offset & 0xFFFF;
                    int adjustment = (bytes & 7) - 8;
                    PUT_COMMAND(commands, 0x08000000 | target, (bytes - adjustment) & 0xFFFF);
                    PUT_COMMAND(commands, 0x04000000, data - align);
                }
            } else {
                align = 0;
            }
            *offset += align;
            filter->position += frames;
            filter->address += frames * 2;
        } else {
            filter->address += frames * 2;
        }
        if (excess) {
            int end = frames * 2 - excess;
            if (end < 0)
                end = 0;
            PUT_COMMAND(commands, 0x02000000 | ((end + *offset) & 0xFFFFFF), excess);
        }
    }
    return commands;
}
