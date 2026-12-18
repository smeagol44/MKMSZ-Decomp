#include "audio_filter.h"

void func_80090174(void *storage, AudioDma (*createDma)(void *), void *heap)
{
    SampleFilter *filter = storage;
    func_80091D00(&filter->base, func_800903B0, func_80090B90, 0);
    filter->field14 = (void *)func_80088DF0(0, 0, heap, 1, 0x20);
    filter->field18 = (void *)func_80088DF0(0, 0, heap, 1, 0x20);
    filter->dma = createDma(&filter->context);
    filter->field3C = 0;
    filter->field40 = 1;
    filter->address = 0;
}
