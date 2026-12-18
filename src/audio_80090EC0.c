#include "audio_filter.h"

AudioCommand *func_80090EC0(void *storage, short *offset, int frames, unsigned sample,
                           AudioCommand *commands)
{
    SynthBus *bus = storage;
    SynthFilter **inputs = bus->inputs;
    int i;

    PUT_COMMAND(commands, 0x020006C0, frames * 2);
    PUT_COMMAND(commands, 0x02000800, frames * 2);
    for (i = 0; i < bus->count; i++)
        commands = inputs[i]->pull(inputs[i], offset, frames, sample, commands);
    return commands;
}
