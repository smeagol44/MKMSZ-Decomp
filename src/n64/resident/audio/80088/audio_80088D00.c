#include "audio_synth.h"
extern void synth_build_graph(void *, SynthConfig *);

void synth_install(void *storage, SynthConfig *config)
{
    if (!field_800A8210) {
        field_800A8210 = storage;
        synth_build_graph(storage, config);
    }
}
