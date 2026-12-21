#include "audio_synth.h"

void synth_set_voice_rate(void *storage, SynthVoice *voice, float rate)
{
    Synth *synth = storage;
    SynthUpdate *update;
    SynthFilter *filter;

    if (voice->unit) {
        update = synth_take_update();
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
