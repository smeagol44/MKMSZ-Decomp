#include "audio_voice.h"

void func_800871DC(SequenceTrack *track)
{
    static int remaining, count;
    static SequenceVoice *voice;
    static short pan;
    static unsigned char value;

    value = track->command[1];
    if (track->fieldE == value) return;
    track->fieldE = value;
    if (field_800A81F4) {
        remaining = track->field11;
        if (remaining) {
            count = field_800BCA80;
            voice = field_800BCA7C;
            while (count--) {
                if (voice->active && voice->trackIndex == track->index) {
                    pan = track->fieldE + voice->subpatch->pan - 64;
                    if (pan > 127) pan = 127;
                    if (pan < 0) pan = 0;
                    func_80089A80(field_800A8210, &field_800BA460[voice->index], pan);
                    if (!--remaining) break;
                }
                voice++;
            }
        }
    }
}
