#include "audio_synth.h"

void func_80089B10(void *storage, SynthVoice *voice, int priority)
{
    voice->priority = priority;
}
