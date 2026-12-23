#include "audio_synth.h"

void alSynSetPriority(void *storage, SynthVoice *voice, int priority)
{
    voice->priority = priority;
}
