#include "audio_delay.h"

DelayBuffer *synth_attach_effect(Synth *synth, short index, SynthConfig *config, void *heap)
{
    synth_init_delay(&synth->aux[index].delay, config, heap);
    synth_effect_parameter(&synth->aux[index].delay, SYNTH_SET_INPUT, &synth->aux[index]);
    synth_add_main_input(synth->mainBus, SYNTH_ADD_INPUT, &synth->aux[index].delay);
    return &synth->aux[index].delay;
}
