#include "audio_voice.h"

extern const double field_800B3D60;
extern float func_800862E0(int);
extern void func_80089930(void *, SynthVoice *, float);

void func_80086D04(SequenceTrack *track)
{
    static int remaining, count;
    static SequenceVoice *voice;
    static short value;
    static float ratio;
    static int adjust;
    double scale;

    value = (track->command[2] << 8) | track->command[1];
    if (value == track->field6) return;
    track->field6 = value;
    remaining = track->field11;
    if (remaining) {
        count = field_800BCA80;
        voice = field_800BCA7C;
        if (count--) {
            scale = field_800B3D60;
            do {
                if (voice->active && voice->trackIndex == track->index) {
                    if (!track->field6)
                        adjust = 0;
                    else if (track->field6 > 0)
                        adjust = voice->subpatch->field9 * track->field6 * scale;
                    else
                        adjust = voice->subpatch->field8 * track->field6 * scale;
                    ratio = func_800862E0(voice->wave->field14 + adjust +
                                          (voice->key - voice->subpatch->key) * 100 -
                                          voice->subpatch->fine);
                    func_80089930(field_800A8210, voice->index + field_800BA460, ratio);
                    if (!--remaining) break;
                }
                voice++;
            } while (count--);
        }
    }
}
