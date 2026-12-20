#include "audio_filter.h"

void synth_init_sample_filter(void *storage, AudioDma (*createDma)(void *), void *heap)
{
    SampleFilter *filter = storage;
    synth_init_filter(&filter->base, func_800903B0, func_80090B90, 0);
    filter->field14 = (void *)audio_arena_allocate(0, 0, heap, 1, 0x20);
    filter->field18 = (void *)audio_arena_allocate(0, 0, heap, 1, 0x20);
    filter->dma = createDma(&filter->context);
    filter->field3C = 0;
    filter->field40 = 1;
    filter->address = 0;
}
