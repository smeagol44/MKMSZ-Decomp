#include "audio_synth.h"

void func_80089930(void *storage, SynthVoice *voice, float rate)
{
    Synth *synth = storage;
    Link *update;
    SynthFilter *filter;

    if (voice->unit) {
        update = func_800892BC();
        if (update) {
            update->sample = synth->nextSample + voice->unit->delay;
            update->type = 7;
            update->value.rate = rate;
            update->next = 0;
            filter = voice->unit->filter;
            filter->param(filter, 3, update);
        }
    }
}
