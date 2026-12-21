#include "audio_voice.h"

void wess_change_sustain(SequenceTrack *track)
{
    /* The preceding handler ends at 800BCD7F. Place the two bytes
     * across the word boundary, then the aligned pointer at 800BCD84. */
    static unsigned char prefix[3], remaining, count;
    static SequenceVoice *voice;

    if (!track->command[1]) {
        track->releaseOnKeyUp = 1;
        remaining = track->voiceCount;
        if (remaining) {
            voice = field_800BCA7C;
            count = field_800BCA80;
            while (count--) {
                if (voice->active && !voice->releasing &&
                    voice->trackIndex == track->index && voice->pendingRelease) {
                    voice->pendingRelease = 0;
                    wess_release_voice(voice);
                    if (!--remaining) break;
                }
                voice++;
            }
        }
    } else {
        track->releaseOnKeyUp = 0;
    }
}
