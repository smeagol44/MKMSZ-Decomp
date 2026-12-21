#include "audio_filter.h"

int synth_output_parameter(void *storage, int mode, void *arg)
{
    OutputFilter *filter = storage;
    switch (mode) {
    case SYNTH_SET_INPUT:
        filter->base.input = arg;
        break;
    case SYNTH_SET_OUTPUT:
        filter->address = arg;
        break;
    }
    return 0;
}
