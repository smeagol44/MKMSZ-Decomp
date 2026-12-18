#include "audio_filter.h"

int func_80090F9C(void *storage, int mode, void *arg)
{
    SynthBus *bus = storage;
    SynthFilter **inputs = bus->inputs;
    if (mode == 2)
        inputs[bus->count++] = arg;
    return 0;
}
