#include "audio_filter.h"
#include "sequence.h"

extern AudioCommand *synth_decode_chunk(AudioCommand *, SampleFilter *, int, int, short, int, int);

AudioCommand *synth_pull_adpcm(void *storage, short *offset, int frames, unsigned sample,
                               AudioCommand *cursor)
{
    AudioCommand *commands = cursor;
    SampleFilter *filter = storage;
    int decoded = 0;
    int adjustment, count, bytes, available, need, blocks;
    int dest, temp, excess, silence, end, loop;
    short src;

    if (!frames)
        return commands;

    PUT_COMMAND(commands, 0x0B000000 | (filter->bookBytes & 0xFFFFFF),
                ((unsigned)filter->wave->loopOrBook + 8) & 0x1FFFFFFF);
    src = 0;
    loop = frames + filter->position > filter->end && filter->loops;
    count = loop ? filter->end - filter->position : frames;
    available = filter->blockOffset ? 16 - filter->blockOffset : 0;
    need = count - available;
    if (need < 0)
        need = 0;
    blocks = (need + 15) >> 4;
    bytes = blocks * 9;
    /* Decode through the loop end, then splice in wrapped spans. */
    if (loop) {
        commands = synth_decode_chunk(commands, filter, need, bytes, *offset, src, filter->decodeFlags);
        if (filter->blockOffset)
            *offset += filter->blockOffset * 2;
        else
            *offset += 32;

        filter->blockOffset = filter->start & 15;
        filter->address = filter->wave->address + ((filter->start >> 4) + 1) * 9;
        filter->position = filter->start;
        dest = *offset;
        /* Only finite, nonzero loop counts are decremented. */
        while (count < frames) {
            temp = (dest + (blocks + 1) * 32) & ~31;
            dest += count * 2;
            frames -= count;
            if (filter->loops != ~0u && filter->loops)
                filter->loops--;
            count = frames < filter->end - filter->start ? frames : filter->end - filter->start;
            adjustment = filter->blockOffset - 16;
            need = count + adjustment;
            if (need < 0)
                need = 0;
            blocks = (need + 15) >> 4;
            commands = synth_decode_chunk(commands, filter, need, blocks * 9, temp,
                                           src, filter->decodeFlags | 2);
            PUT_COMMAND(commands, 0x0A000000 | ((temp + filter->blockOffset * 2) & 0xFFFFFF),
                        ((unsigned)dest << 16) | ((count * 2) & 0xFFFF));
        }
        filter->blockOffset = (frames + filter->blockOffset) & 15;
        filter->position += frames;
        filter->address += blocks * 9;
        return commands;
    } else {
        /* A request past the wave end advances through silence. */
        excess = filter->address + bytes - (filter->wave->address + filter->wave->length);
        if (excess < 0)
            excess = 0;
        count = blocks * 16;
        silence = excess / 9 * 16;
        if (silence > count + available)
            silence = count + available;
        bytes -= excess;
        if (silence - (silence & 15) < frames) {
            decoded = 1;
            commands = synth_decode_chunk(commands, filter, count - silence, bytes,
                                           *offset, src, filter->decodeFlags);
            if (filter->blockOffset)
                *offset += filter->blockOffset * 2;
            else
                *offset += 32;

            filter->blockOffset = (frames + filter->blockOffset) & 15;
            filter->position += frames;
            filter->address += blocks * 9;
        } else {
            filter->blockOffset = 0;
            filter->address += blocks * 9;
        }
        if (silence) {
            filter->blockOffset = 0;
            end = decoded ? (available + count - silence) * 2 : 0;
            PUT_COMMAND(commands, 0x02000000 | ((end + *offset) & 0xFFFFFF), silence * 2);
        }
    }
    return commands;
}
