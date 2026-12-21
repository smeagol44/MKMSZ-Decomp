#include "audio_synth.h"

void synth_release_voice(void *storage, SynthVoice *voice)
{
    Synth *synth = storage;
    SynthUpdate *update;
    SynthFilter *filter;

    if (voice->unit) {
        if (voice->unit->delay) {
            update = synth_take_update();
            if (update) {
                update->sample = synth->nextSample + voice->unit->delay;
                update->type = SYNTH_RELEASE_UNIT;
                update->value.unit = voice->unit;
                filter = voice->unit->filter;
                filter->param(filter, SYNTH_QUEUE_UPDATE, update);
                voice->unit = 0;
            }
        } else {
            synth_defer_unit(synth, voice->unit);
            voice->unit = 0;
        }
    }
}
