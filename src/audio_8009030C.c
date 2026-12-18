#include "audio_filter.h"

void func_8009030C(void *storage, void *inputs, int count)
{
    SynthBus *bus = storage;
    func_80091D00(&bus->filter, func_80091D20, func_80091E60, 7);
    bus->count = 0;
    bus->capacity = count;
    bus->inputs = inputs;
}
