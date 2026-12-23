#include "audio_filter.h"

void alMainBusNew(void *storage, void *inputs, int count)
{
    SynthBus *bus = storage;
    alFilterNew(&bus->filter, alMainBusPull, alMainBusParam, 7);
    bus->count = 0;
    bus->capacity = count;
    bus->inputs = inputs;
}
