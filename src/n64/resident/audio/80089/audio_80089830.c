#include "audio_synth.h"

void synth_start_voice(void *storage, SynthVoice *voice, void *wave, float rate,
                   unsigned short level, unsigned char pan, unsigned char control15, int usec)
{
    Synth *synth = storage;
    SynthUpdate *update;
    SynthFilter *filter;

    if (voice->unit) {
        update = synth_take_update();
        if (update) {
            update->sample = synth->nextSample + voice->unit->delay;
            update->next = 0;
            update->type = SYNTH_START_VOICE;
            update->bypass = voice->field1A;
            update->data.start.pan = pan;
            update->data.start.level = level;
            update->data.start.control15 = control15;
            update->value.rate = rate;
            update->attackSamples = synth_aligned_samples_for_usec(synth, usec);
            update->wave = wave;
            filter = voice->unit->filter;
            filter->param(filter, SYNTH_QUEUE_UPDATE, update);
        }
    }
}
