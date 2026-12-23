#include "audio_filter.h"
extern const double field_800B4070;

AudioCommand *alResamplePull(void *storage, short *dest, int frames, unsigned sample,
                              AudioCommand *commands)
{
    RateFilter *filter = storage;
    short offset = 0x140;
    SynthFilter *input = filter->base.input;
    float total;
    int count;
    float pitch;

    if (!frames)
        return commands;
    if (filter->bypass) {
        commands = input->pull(input, &offset, frames, sample, commands);
        PUT_COMMAND(commands, 0x0A000000 | (offset & 0xFFFFFF),
            (((unsigned)*dest & 0xFFFF) << 16) | ((frames * 2) & 0xFFFF));
    } else {
        if (filter->rate > field_800B4070)
            filter->rate = 1.99996f;
        filter->rate = (int)(filter->rate * 32768.0f) / 32768.0f;
        total = filter->fraction + filter->rate * frames;
        count = (int)total;
        filter->fraction = total - count;
        commands = input->pull(input, &offset, count, sample, commands);
        pitch = filter->rate;
        /* Keep the returned cursor together for both packet writes. */
        __asm__("" : "=r"(commands) : "0"(commands));
        PUT_COMMAND(commands, 0x08000000 | (offset & 0xFFFF),
            (((unsigned)*dest & 0xFFFF) << 16) | ((frames * 2) & 0xFFFF));
        PUT_COMMAND(commands, 0x05000000 | ((filter->resampleFlags & 0xFF) << 16)
            | ((int)(pitch * 32768.0f) & 0xFFFF), osVirtualToPhysical(filter->resampleState));
        filter->resampleFlags = 0;
    }
    return commands;
}
