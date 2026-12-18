#include "audio_filter.h"

void func_80090368(SynthFilter *base)
{
    OutputFilter *output = (OutputFilter *)base;
    func_80091D00(base, func_80092D20, func_80092E20, 3);
    output->address = 0;
    output->field18 = 1;
}
