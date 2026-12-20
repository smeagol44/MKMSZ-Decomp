#include "audio_filter.h"
#include "library_diagnostic.h"

extern char field_800B3F70[], field_800B3F74[];
extern short synth_pan_gain[];
extern void synth_return_update(SynthUpdate *);
extern AudioCommand *synth_mix_voice(void *, short *, short *, int, unsigned, AudioCommand *);
extern float synth_advance_level(float, int, int, int);

AudioCommand *synth_pull_voice(void *storage, short *offset, int frames, unsigned sample,
                               AudioCommand *commands)
{
    /* s0 identifies the voice. s4 keeps the input owner across start callbacks. */
    register VoiceFilter *filter __asm__("$16") = storage;

    unsigned current = sample;
    short dest = 0, source = 0;
    int span;
    SynthUpdate *update;
    SynthFilter *input;
    SynthUpdate *done;
    register SynthUpdate *release __asm__("$2");
    register SynthFilter *owner __asm__("$20");

    while (filter->head) {
        register unsigned previous __asm__("$3") = current;
        SynthUpdate *pending = filter->head;
        /* Keep the previous sample separate from the next queued time. */
        __asm__("" : "=r"(previous) : "0"(previous), "r"(pending) : "memory");
        span = pending->sample - previous;
        current = pending->sample;
        if (span > frames)
            break;
        if (span < 0)
            library_diagnostic_stub(field_800B3F70, field_800B3F74, 0x69);
        if (span > 160)
            library_diagnostic_stub(field_800B3F70, field_800B3F74, 0x6A);
        switch (filter->head->type) {
        case SYNTH_START_VOICE:
            owner = &filter->base;
            update = filter->head;
            if (update->bypass)
                filter->base.param(filter, 8, 0);
            filter->base.param(filter, 5, update->wave);
            filter->base.param(filter, 9, 0);
            filter->resetMix = 1;
            filter->elapsed = 0;
            filter->duration = update->attackSamples;
            filter->level = ((short)update->data.start.level * (short)update->data.start.level) >> 15;
            filter->pan = update->data.start.pan;
            filter->mixA = synth_pan_gain[update->data.start.control15];
            filter->mixB = synth_pan_gain[127 - update->data.start.control15];
            if (update->attackSamples) {
                filter->levelA = 1;
                filter->levelB = 1;
            } else {
                filter->levelA = (filter->level * synth_pan_gain[filter->pan]) >> 15;
                filter->levelB = (filter->level * synth_pan_gain[127 - filter->pan]) >> 15;
            }
            input = owner->input;
            if (input)
                input->param(input, SYNTH_CHANGE_RATE, (void *)update->value.integer);
            break;
        case SYNTH_RAMP_LEVEL:
        case SYNTH_CONTROL_BYTE:
        case 16:
            commands = synth_mix_voice(filter, &source, &dest, span, sample, commands);
            if (filter->elapsed >= filter->duration) {
                filter->targetA = (filter->level * synth_pan_gain[filter->pan]) >> 15;
                filter->targetB = (filter->level * synth_pan_gain[127 - filter->pan]) >> 15;
                filter->elapsed = filter->duration;
                filter->levelA = filter->targetA;
                filter->levelB = filter->targetB;
            } else {
                filter->levelA = synth_advance_level(filter->levelA, filter->elapsed,
                                                      filter->wholeA, (unsigned short)filter->fractionA);
                filter->levelB = synth_advance_level(filter->levelB, filter->elapsed,
                                                      filter->wholeB, (unsigned short)filter->fractionB);
            }
            if (!filter->levelA)
                filter->levelA = 1;
            if (!filter->levelB)
                filter->levelB = 1;
            if (filter->head->type == SYNTH_CONTROL_BYTE)
                filter->pan = filter->head->value.integer;
            if (filter->head->type == SYNTH_RAMP_LEVEL) {
                filter->elapsed = 0;
                filter->level = (filter->head->value.integer * filter->head->value.integer) >> 15;
                filter->duration = filter->head->data.duration;
            }
            if (filter->head->type == 16) {
                filter->mixA = synth_pan_gain[filter->head->value.integer];
                filter->mixB = synth_pan_gain[127 - filter->head->value.integer];
            }
            filter->resetMix = 1;
            break;
        /* A second start form uses the wave in the first payload word. */
        case 14:
            update = filter->head;
            if (update->bypass)
                filter->base.param(filter, 8, 0);
            filter->base.param(filter, 5, (void *)update->value.integer);
            filter->base.param(filter, 9, 0);
            break;
        case SYNTH_STOP_VOICE:
            commands = synth_mix_voice(filter, &source, &dest, span, sample, commands);
            filter->base.param(filter, 4, 0);
            break;
        case SYNTH_RELEASE_UNIT:
            release = filter->head;
            release->value.unit->delay = 0;
            synth_defer_unit(field_800A8210, release->value.unit);
            break;
        default:
            commands = synth_mix_voice(filter, &source, &dest, span, sample, commands);
            filter->base.param(filter, filter->head->type, (void *)filter->head->value.integer);
            break;
        }
        /* The callback chain may have touched the queue. Reload its head. */
        frames -= span;
        dest += span * 2;
        done = filter->head;
        filter->head = done->next;
        if (!filter->head)
            filter->tail = 0;
        synth_return_update(done);
    }
    commands = synth_mix_voice(filter, &source, &dest, frames, sample, commands);
    if (filter->elapsed > filter->duration)
        filter->elapsed = filter->duration;
    return commands;
}
