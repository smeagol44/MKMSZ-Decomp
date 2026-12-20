#include "audio_filter.h"
extern char field_800B4100[], field_800B4104[];
extern void func_8008FB70(char *, char *, int);

AudioCommand *synth_pull_output(void *storage, short *offset, int frames, unsigned sample,
                           AudioCommand *cursor)
{
    AudioCommand *commands = cursor;
    OutputFilter *filter = storage;
    SynthFilter *input = filter->base.input;
    if (!input)
        func_8008FB70(field_800B4100, field_800B4104, 0x23);
    commands = input->pull(input, offset, frames, sample, commands);
    /* Keep the returned cursor in one register before advancing it. */
    __asm__("" : "=r"(commands) : "0"(commands));
    PUT_COMMAND(commands, 0x08000000, (frames * 2) & 0xFFFF);
    PUT_COMMAND(commands, 0x0D000000, 0x04400580);
    PUT_COMMAND(commands, 0x08000000, (frames * 4) & 0xFFFF);
    PUT_COMMAND(commands, 0x06000000, (unsigned)filter->address);
    return commands;
}
