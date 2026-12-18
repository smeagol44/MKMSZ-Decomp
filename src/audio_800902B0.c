#include "audio_filter.h"

void func_800902B0(SynthAux *aux, void *inputs, int count)
{
    func_80091D00(&aux->bus.filter, func_80090EC0, func_80090F9C, 6);
    aux->bus.count = 0;
    aux->bus.capacity = count;
    aux->bus.inputs = inputs;
}
