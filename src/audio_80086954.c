#include "audio_voice.h"

void func_80086954(SequenceTrack *unused)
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
                    func_800876C4(voice);
                } else if (voice->bit5 && voice->time + voice->subpatch->fieldC < *field_800BCA88) {
                    func_80087964(voice);
                }
                if (!--remaining) break;
            }
            voice++;
        }
    }
}
