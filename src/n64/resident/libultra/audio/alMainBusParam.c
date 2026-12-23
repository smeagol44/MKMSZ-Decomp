#include "audio_filter.h"

int alMainBusParam(void *storage, int mode, void *arg)
{
    SynthBus *bus = storage;
    SynthFilter **inputs = bus->inputs;
    if (mode == SYNTH_ADD_INPUT)
        inputs[bus->count++] = arg;
    return 0;
}
