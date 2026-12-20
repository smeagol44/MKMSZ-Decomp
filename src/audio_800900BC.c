#include "audio_filter.h"

void synth_init_voice_filter(void *storage, void *heap)
{
    VoiceFilter *filter = storage;
    synth_init_filter(&filter->base, synth_pull_voice, synth_voice_parameter, 4);
    filter->mixState = (void *)audio_arena_allocate(0, 0, heap, 1, 0x50);
    filter->resetMix = 1;
    filter->active = 0;
    filter->level = 1;
    filter->targetA = 1;
    filter->targetB = 1;
    filter->levelA = 1;
    filter->levelB = 1;
    filter->mixA = 0;
    filter->mixB = 0;
    /* The stock initializer repeats the following two stores. */
    filter->wholeA = 1;
    filter->fractionA = 0;
    filter->wholeA = 1;
    filter->fractionA = 0;
    filter->elapsed = 0;
    filter->duration = 0;
    filter->pan = 0;
    filter->head = 0;
    filter->tail = 0;
    filter->field44 = 0;
}
