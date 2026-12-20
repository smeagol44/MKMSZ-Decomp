#include "audio_synth.h"

void synth_ramp_voice_level(void *storage, SynthVoice *voice, short value, int usec)
{
    Synth *synth = storage;
    SynthUpdate *update;
    SynthFilter *filter;

    if (voice->unit) {
        update = synth_take_update();
        if (update) {
            update->sample = synth->nextSample + voice->unit->delay;
            update->type = SYNTH_RAMP_LEVEL;
            update->value.integer = value;
            update->data.duration = synth_aligned_samples_for_usec(synth, usec);
            update->next = 0;
            filter = voice->unit->filter;
            filter->param(filter, SYNTH_QUEUE_UPDATE, update);
        }
    }
}
