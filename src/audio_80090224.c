#include "audio_filter.h"

void synth_init_rate_filter(void *storage, void *heap)
{
    RateFilter *filter = storage;
    synth_init_filter(&filter->base, func_80091E90, func_8009207C, 1);
    filter->resampleState = (void *)audio_arena_allocate(0, 0, heap, 1, 0x20);
    filter->fraction = 0;
    filter->resampleFlags = 1;
    filter->field30 = 0;
    filter->field1C = 0;
    filter->field28 = 0;
    filter->field2C = 0;
    filter->rate = 1.0f;
}
