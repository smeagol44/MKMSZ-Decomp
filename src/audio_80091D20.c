#include "audio_filter.h"

AudioCommand *synth_pull_main_bus(void *storage, short *offset, int frames, unsigned sample,
                           AudioCommand *commands)
{
    SynthBus *bus = storage;
    SynthFilter **inputs = bus->inputs;
    int i;

    PUT_COMMAND(commands, 0x02000440, frames * 2);
    PUT_COMMAND(commands, 0x02000580, frames * 2);
    for (i = 0; i < bus->count; i++) {
        commands = inputs[i]->pull(inputs[i], offset, frames, sample, commands);
        PUT_COMMAND(commands, 0x08000000, (frames * 2) & 0xFFFF);
        PUT_COMMAND(commands, 0x0C007FFF, 0x06C00440);
        PUT_COMMAND(commands, 0x0C007FFF, 0x08000580);
    }
    return commands;
}
