#include "audio_voice.h"

void wess_poll_voices(SequenceTrack *unused)
{
    static int remaining, count;
    static SequenceVoice *voice;

    remaining = field_800BCA70->activeVoices;
    if (remaining) {
        count = field_800BCA80;
        voice = field_800BCA7C;
        while (count--) {
            if (voice->active) {
                if (voice->releasing && voice->time < *field_800BCA88) {
                    wess_retire_voice(voice);
                } else if (voice->attacking && voice->time + voice->subpatch->attackMs < *field_800BCA88) {
                    wess_begin_voice_decay(voice);
                }
                if (!--remaining) break;
            }
            voice++;
        }
    }
}
