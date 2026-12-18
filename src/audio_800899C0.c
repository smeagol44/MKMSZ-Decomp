#include "audio_synth.h"

void func_800899C0(void *storage, SynthVoice *voice, short value, int usec)
{
    Synth *synth = storage;
    Link *update;
    SynthFilter *filter;

    if (voice->unit) {
        update = func_800892BC();
        if (update) {
            update->sample = synth->nextSample + voice->unit->delay;
            update->type = 11;
            update->value.integer = value;
            update->data.duration = func_800893DC(synth, usec);
            update->next = 0;
            filter = voice->unit->filter;
            filter->param(filter, 3, update);
        }
    }
}
