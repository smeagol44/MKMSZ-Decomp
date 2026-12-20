#include "audio_synth.h"

extern void func_8008FC24(unsigned *, SynthConfig *, void *);
extern int synth_effect_parameter(unsigned *, int, unsigned);

unsigned *synth_attach_effect(Synth *synth, short index, SynthConfig *config, void *heap)
{
    func_8008FC24(synth->aux[index].data, config, heap);
    synth_effect_parameter(synth->aux[index].data, 1, (unsigned)&synth->aux[index]);
    synth_add_main_input(synth->mainBus, SYNTH_ADD_INPUT, synth->aux[index].data);
    return synth->aux[index].data;
}
