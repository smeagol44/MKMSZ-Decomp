#include "audio_synth.h"

void synth_set_voice_priority(void *storage, SynthVoice *voice, int priority)
{
    voice->priority = priority;
}
