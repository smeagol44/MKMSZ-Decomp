#include "audio_synth.h"

void alSynSetPan(void *storage, SynthVoice *voice, unsigned char value)
{
    Synth *synth = storage;
    SynthUpdate *update;
    SynthFilter *filter;

    if (voice->unit) {
        update = __allocParam();
        if (update) {
            update->sample = synth->nextSample + voice->unit->delay;
            update->type = SYNTH_CONTROL_BYTE;
            update->value.integer = value;
            update->next = 0;
            filter = voice->unit->filter;
            filter->param(filter, SYNTH_QUEUE_UPDATE, update);
        }
    }
}
