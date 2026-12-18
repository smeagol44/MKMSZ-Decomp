#include "audio_synth.h"

void func_80089530(void *storage, SynthVoice *voice)
{
    Synth *synth = storage;
    Link *update;
    SynthFilter *filter;

    if (voice->unit) {
        if (voice->unit->delay) {
            update = func_800892BC();
            if (update) {
                update->sample = synth->nextSample + voice->unit->delay;
                update->type = 0;
                update->value.unit = voice->unit;
                filter = voice->unit->filter;
                filter->param(filter, 3, update);
                voice->unit = 0;
            }
        } else {
            func_80089354(synth, voice->unit);
            voice->unit = 0;
        }
    }
}
