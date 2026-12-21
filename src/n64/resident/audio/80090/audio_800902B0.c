#include "audio_filter.h"

void synth_init_aux_bus(SynthAux *aux, void *inputs, int count)
{
    synth_init_filter(&aux->bus.filter, synth_pull_aux_bus, synth_add_aux_input, 6);
    aux->bus.count = 0;
    aux->bus.capacity = count;
    aux->bus.inputs = inputs;
}
