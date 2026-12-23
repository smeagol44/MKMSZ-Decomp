#include "audio_delay.h"

DelayBuffer *alSynAllocFX(Synth *synth, short index, SynthConfig *config, void *heap)
{
    alFxNew(&synth->aux[index].delay, config, heap);
    alFxParam(&synth->aux[index].delay, SYNTH_SET_INPUT, &synth->aux[index]);
    alMainBusParam(synth->mainBus, SYNTH_ADD_INPUT, &synth->aux[index].delay);
    return &synth->aux[index].delay;
}
