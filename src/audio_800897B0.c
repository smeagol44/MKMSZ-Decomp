#include "audio_synth.h"

void synth_stop_voice(void *storage, SynthVoice *voice)
{
    Synth *synth = storage;
    SynthUpdate *update;
    SynthFilter *filter;

    if (voice->unit) {
        update = synth_take_update();
        if (update) {
            update->sample = synth->nextSample + voice->unit->delay;
            update->type = SYNTH_STOP_VOICE;
            update->next = 0;
            filter = voice->unit->filter;
            filter->param(filter, SYNTH_QUEUE_UPDATE, update);
        }
    }
}
