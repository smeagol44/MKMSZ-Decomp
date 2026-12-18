#include "audio_synth.h"
extern void func_80088E40(void *, SynthConfig *);

void func_80088D00(void *storage, SynthConfig *config)
{
    if (!field_800A8210) {
        field_800A8210 = storage;
        func_80088E40(storage, config);
    }
}
