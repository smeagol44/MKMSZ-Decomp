#include "audio_synth.h"
extern void alSynNew(void *, SynthConfig *);

void alInit(void *storage, SynthConfig *config)
{
    if (!alGlobals) {
        alGlobals = storage;
        alSynNew(storage, config);
    }
}
