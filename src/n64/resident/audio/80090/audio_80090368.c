#include "audio_filter.h"

void synth_init_output(SynthFilter *base)
{
    OutputFilter *output = (OutputFilter *)base;
    synth_init_filter(base, synth_pull_output, synth_output_parameter, 3);
    output->address = 0;
    output->field18 = 1;
}
