#include "audio_filter.h"

void func_80090224(void *storage, void *heap)
{
    RateFilter *filter = storage;
    func_80091D00(&filter->base, func_80091E90, func_8009207C, 1);
    filter->field14 = (void *)func_80088DF0(0, 0, heap, 1, 0x20);
    filter->field20 = 0;
    filter->field24 = 1;
    filter->field30 = 0;
    filter->field1C = 0;
    filter->field28 = 0;
    filter->field2C = 0;
    filter->rate = 1.0f;
}
