#include "audio_filter.h"

void alLoadNew(void *storage, AudioDma (*createDma)(void *), void *heap)
{
    SampleFilter *filter = storage;
    alFilterNew(&filter->base, alAdpcmPull, alLoadParam, 0);
    filter->decodeState = (void *)alHeapDBAlloc(0, 0, heap, 1, 0x20);
    filter->loopState = (void *)alHeapDBAlloc(0, 0, heap, 1, 0x20);
    filter->dma = createDma(&filter->context);
    filter->blockOffset = 0;
    filter->decodeFlags = 1;
    filter->address = 0;
}
