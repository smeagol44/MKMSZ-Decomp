#include "audio_filter.h"

void alSaveNew(SynthFilter *base)
{
    OutputFilter *output = (OutputFilter *)base;
    alFilterNew(base, alSavePull, alSaveParam, 3);
    output->address = 0;
    output->field18 = 1;
}
