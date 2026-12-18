#include "audio_filter.h"

void func_800900BC(void *storage, void *heap)
{
    VoiceFilter *filter = storage;
    func_80091D00(&filter->base, func_80090FD0, func_8009151C, 4);
    filter->field14 = (void *)func_80088DF0(0, 0, heap, 1, 0x50);
    filter->field38 = 1;
    filter->field48 = 0;
    filter->field1A = 1;
    filter->field28 = 1;
    filter->field2E = 1;
    filter->field1C = 1;
    filter->field1E = 1;
    filter->field20 = 0;
    filter->field22 = 0;
    /* The stock initializer repeats the following two stores. */
    filter->field26 = 1;
    filter->field24 = 0;
    filter->field26 = 1;
    filter->field24 = 0;
    filter->field30 = 0;
    filter->field34 = 0;
    filter->field18 = 0;
    filter->head = 0;
    filter->tail = 0;
    filter->field44 = 0;
}
