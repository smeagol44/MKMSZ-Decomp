#include "audio_filter.h"

int synth_rate_parameter(void *storage, int mode, void *arg)
{
    /* Keep the rate-specific stores separate from the base pointer in a0. */
    register RateFilter *filter __asm__("$3") = storage;
    SynthFilter *input;
    /* The callback passes the float bit pattern in one argument word. */
    union {void *arg; float rate;} bits;
    switch (mode) {
    case SYNTH_SET_INPUT:
        ((SynthFilter *)storage)->input = arg;
        break;
    case 4:
        filter->fraction = 0;
        filter->resampleFlags = 1;
        filter->field30 = 0;
        filter->bypass = 0;
        input = ((SynthFilter *)storage)->input;
        if (input)
            input->param(input, 4, 0);
        break;
    case 9:
        filter->field30 = 1;
        input = ((SynthFilter *)storage)->input;
        if (input)
            input->param(input, 9, 0);
        break;
    case SYNTH_CHANGE_RATE:
        bits.arg = arg;
        filter->rate = bits.rate;
        break;
    case 8:
        filter->bypass = 1;
        break;
    default:
        input = ((SynthFilter *)storage)->input;
        if (input)
            input->param(input, mode, arg);
        break;
    }
    return 0;
}
