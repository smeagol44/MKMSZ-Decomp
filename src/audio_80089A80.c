#include "audio_synth.h"

void func_80089A80(void *storage, SynthVoice *voice, unsigned char value)
{
    Synth *synth = storage;
    Link *update;
    SynthFilter *filter;

    if (voice->unit) {
        update = func_800892BC();
        if (update) {
            update->sample = synth->nextSample + voice->unit->delay;
            update->type = 12;
            update->value.integer = value;
            update->next = 0;
            filter = voice->unit->filter;
            filter->param(filter, 3, update);
        }
    }
}
