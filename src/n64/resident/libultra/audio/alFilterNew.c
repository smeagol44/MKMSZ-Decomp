#include "audio_synth.h"


void alFilterNew(SynthFilter *filter, SynthPull pull, SynthParam param, unsigned type)
{
    filter->input = 0;
    filter->pull = pull;
    filter->param = param;
    filter->fieldC = 0;
    filter->fieldE = 0;
    filter->type = type;
}
