#include "audio_synth.h"

extern void func_8008FC24(unsigned *, SynthConfig *, void *);
extern int func_800924F0(unsigned *, int, unsigned);

unsigned *func_80089B20(Synth *synth, short index, SynthConfig *config, void *heap)
{
    func_8008FC24(synth->aux[index].data, config, heap);
    func_800924F0(synth->aux[index].data, 1, (unsigned)&synth->aux[index]);
    func_80091E60(synth->field30, 2, synth->aux[index].data);
    return synth->aux[index].data;
}
