#include "audio_filter.h"

int func_80092E20(void *storage, int mode, void *arg)
{
    OutputFilter *filter = storage;
    switch (mode) {
    case 1:
        filter->base.input = arg;
        break;
    case 6:
        filter->address = arg;
        break;
    }
    return 0;
}
