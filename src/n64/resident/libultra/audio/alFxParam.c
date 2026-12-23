#include "audio_synth.h"


int alFxParam(void *storage, int mode, void *value)
{
    if (mode == SYNTH_SET_INPUT) ((SynthFilter *)storage)->input = value;
    return 0;
}
