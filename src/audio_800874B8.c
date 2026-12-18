#include "audio_voice.h"

void func_800874B8(SequenceTrack *track)
{
    static int remaining, count;
    static SequenceVoice *voice;
    static unsigned char value;

    value = track->command[1];
    if (track->fieldC == value) return;
    track->fieldC = value;
    remaining = track->field11;
    if (remaining) {
        voice = field_800BCA7C;
        count = field_800BCA80;
        while (count--) {
            if (voice->active && voice->trackIndex == track->index) {
                func_80089A80(field_800A8210, &field_800BA460[voice->index], value);
                if (!--remaining) break;
            }
            voice++;
        }
    }
}
