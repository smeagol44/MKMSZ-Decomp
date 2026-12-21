#include "audio_synth.h"

int synth_allocate_voice(void *storage, SynthVoice *voice, VoiceConfig *config)
{
    Synth *synth = storage;
    VoiceUnit *unit = 0;
    SynthFilter *filter;
    SynthUpdate *update;
    int replace;

    voice->priority = config->priority;
    voice->field1A = config->field4;
    voice->fieldC = 0;
    voice->field18 = config->field2;
    voice->field14 = 0;
    voice->unit = 0;
    replace = synth_select_unit(synth, &unit, config->priority);
    if (unit) {
        filter = unit->filter;
        if (replace) {
            /* The generic steal path requires one update. The WESS caller
             * retires its own victim first, returning the physical unit to
             * pending even when the update queue is empty. See omega12-voice. */
            unit->delay = 512;
            unit->voice->unit = 0;
            update = synth_take_update();
            update->sample = synth->nextSample;
            update->type = SYNTH_RAMP_LEVEL;
            update->value.integer = 0;
            update->data.duration = unit->delay - 64;
            filter->param(filter, SYNTH_QUEUE_UPDATE, update);
            update = synth_take_update();
            if (update) {
                update->sample = synth->nextSample + unit->delay;
                update->type = SYNTH_STOP_VOICE;
                update->next = 0;
                filter->param(filter, SYNTH_QUEUE_UPDATE, update);
            }
        } else {
            unit->delay = 0;
        }
        unit->voice = voice;
        voice->unit = unit;
    }
    return unit != 0;
}
