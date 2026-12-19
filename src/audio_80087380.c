#include "audio_voice.h"

void func_80087380(SequenceTrack *track)
{
    /* The preceding handler ends at 800BCD7F. Place the two bytes
     * across the word boundary, then the aligned pointer at 800BCD84. */
    static unsigned char prefix[3], remaining, count;
    static SequenceVoice *voice;

    if (!track->command[1]) {
        track->bit0 = 1;
        remaining = track->field11;
        if (remaining) {
            voice = field_800BCA7C;
            count = field_800BCA80;
            while (count--) {
                if (voice->active && !voice->releasing &&
                    voice->trackIndex == track->index && voice->field7) {
                    voice->field7 = 0;
                    func_8008789C(voice);
                    if (!--remaining) break;
                }
                voice++;
            }
        }
    } else {
        track->bit0 = 0;
    }
}
