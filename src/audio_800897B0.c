#include "audio_synth.h"

void func_800897B0(void *storage, SynthVoice *voice)
{
    Synth *synth = storage;
    Link *update;
    SynthFilter *filter;

    if (voice->unit) {
        update = func_800892BC();
        if (update) {
            update->sample = synth->nextSample + voice->unit->delay;
            update->type = 15;
            update->next = 0;
            filter = voice->unit->filter;
            filter->param(filter, 3, update);
        }
    }
}
