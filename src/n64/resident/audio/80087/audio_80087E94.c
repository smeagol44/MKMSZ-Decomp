#include "audio_voice.h"

void wess_note_off(SequenceTrack *track)
{
    static int count;
    static SequenceVoice *voice;

    voice = field_800BCA7C;
    count = field_800BCA80;
    while (count--) {
        /* Explicit byte dereference preserves IDO's comparison order. */
        if (voice->active && !voice->releasing &&
            track->command[1] == *(unsigned char *)&voice->key &&
            voice->trackIndex == track->index) {
            if (track->releaseOnKeyUp) {
                wess_release_voice(voice);
            } else {
                voice->pendingRelease = 1;
            }
        }
        ++voice;
    }
}
