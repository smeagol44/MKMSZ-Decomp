#include "audio_filter.h"

void synth_init_sample_filter(void *storage, AudioDma (*createDma)(void *), void *heap)
{
    SampleFilter *filter = storage;
    synth_init_filter(&filter->base, synth_pull_adpcm, synth_sample_parameter, 0);
    filter->decodeState = (void *)audio_arena_allocate(0, 0, heap, 1, 0x20);
    filter->loopState = (void *)audio_arena_allocate(0, 0, heap, 1, 0x20);
    filter->dma = createDma(&filter->context);
    filter->blockOffset = 0;
    filter->decodeFlags = 1;
    filter->address = 0;
}
