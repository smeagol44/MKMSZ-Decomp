#include "audio_filter.h"

void alResampleNew(void *storage, void *heap)
{
    RateFilter *filter = storage;
    alFilterNew(&filter->base, alResamplePull, alResampleParam, 1);
    filter->resampleState = (void *)alHeapDBAlloc(0, 0, heap, 1, 0x20);
    filter->fraction = 0;
    filter->resampleFlags = 1;
    filter->field30 = 0;
    filter->bypass = 0;
    filter->field28 = 0;
    filter->field2C = 0;
    filter->rate = 1.0f;
}
