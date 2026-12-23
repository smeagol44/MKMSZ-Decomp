#include "audio_filter.h"
#include "library_diagnostic.h"

extern char field_800B3F70[], field_800B3F74[];
extern short synth_pan_gain[];

AudioCommand *_pullSubFrame(void *storage, short *source, short *offset,
                              int frames, unsigned sample, AudioCommand *commands)
{
    VoiceFilter *filter = storage;
    SynthFilter *input = filter->base.input;

    if (filter->active != 1 || !frames)
        return commands;
    /* Graph construction binds the input before this voice joins the bus. */
    if (!input)
        libultra_assert(field_800B3F70, field_800B3F74, 0x170);
    commands = input->pull(input, source, frames, sample, commands);

    PUT_COMMAND(commands, 0x08000000 | (*source & 0xFFFF),
                ((unsigned)(*offset + 0x440) << 16) | ((frames * 2) & 0xFFFF));
    PUT_COMMAND(commands, 0x08080000 | ((*offset + 0x580) & 0xFFFF),
                ((unsigned)(*offset + 0x6C0) << 16) | ((*offset + 0x800) & 0xFFFF));
    /* Reset supplies new pairs of levels and ramp factors to the mixer. */
    if (filter->resetMix) {
        filter->resetMix = 0;
        filter->targetA = (filter->level * synth_pan_gain[filter->pan]) >> 15;
        filter->wholeA = _getRate(filter->levelA, filter->targetA, filter->duration, &filter->fractionA);
        filter->targetB = (filter->level * synth_pan_gain[127 - filter->pan]) >> 15;
        filter->wholeB = _getRate(filter->levelB, filter->targetB, filter->duration, &filter->fractionB);

        PUT_COMMAND(commands, 0x09060000 | (filter->levelA & 0xFFFF), 0);
        PUT_COMMAND(commands, 0x09040000 | (filter->levelB & 0xFFFF), 0);
        PUT_COMMAND(commands, 0x09020000 | (filter->targetA & 0xFFFF),
                    ((unsigned)(filter->wholeA & 0xFFFF) << 16) | (filter->fractionA & 0xFFFF));
        PUT_COMMAND(commands, 0x09000000 | (filter->targetB & 0xFFFF),
                    ((unsigned)(filter->wholeB & 0xFFFF) << 16) | (filter->fractionB & 0xFFFF));
        PUT_COMMAND(commands, 0x09080000 | (filter->mixA & 0xFFFF), filter->mixB & 0xFFFF);
        PUT_COMMAND(commands, 0x03090000, osVirtualToPhysical(filter->mixState));
    } else {
        PUT_COMMAND(commands, 0x03080000, osVirtualToPhysical(filter->mixState));
    }
    *source += frames * 2;
    filter->elapsed += frames;
    return commands;
}
