#include "audio_voice.h"

void func_80087E94(SequenceTrack *track)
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
            if (track->bit0) {
                func_8008789C(voice);
            } else {
                voice->field7 = 1;
            }
        }
        ++voice;
    }
}
