#include "audio_filter.h"

void synth_init_main_bus(void *storage, void *inputs, int count)
{
    SynthBus *bus = storage;
    synth_init_filter(&bus->filter, synth_pull_main_bus, synth_add_main_input, 7);
    bus->count = 0;
    bus->capacity = count;
    bus->inputs = inputs;
}
