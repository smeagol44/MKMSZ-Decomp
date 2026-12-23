#include "audio_synth.h"

void alSynSetPitch(void *storage, SynthVoice *voice, float rate)
{
    Synth *synth = storage;
    SynthUpdate *update;
    SynthFilter *filter;

    if (voice->unit) {
        update = __allocParam();
        if (update) {
            update->sample = synth->nextSample + voice->unit->delay;
            update->type = SYNTH_CHANGE_RATE;
            update->value.rate = rate;
            update->next = 0;
            filter = voice->unit->filter;
            filter->param(filter, SYNTH_QUEUE_UPDATE, update);
        }
    }
}
