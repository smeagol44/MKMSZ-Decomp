#include "audio_filter.h"

void alAuxBusNew(SynthAux *aux, void *inputs, int count)
{
    alFilterNew(&aux->bus.filter, alAuxBusPull, alAuxBusParam, 6);
    aux->bus.count = 0;
    aux->bus.capacity = count;
    aux->bus.inputs = inputs;
}
