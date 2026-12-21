#include "audio_voice.h"

extern const double field_800B3D60;
extern float wess_pitch_ratio(int);
extern void synth_set_voice_rate(void *, SynthVoice *, float);

void wess_change_pitch(SequenceTrack *track)
{
    static int remaining, count;
    static SequenceVoice *voice;
    static short value;
    static float ratio;
    static int adjust;
    double scale;

    value = (track->command[2] << 8) | track->command[1];
    if (value == track->pitchBend) return;
    track->pitchBend = value;
    remaining = track->voiceCount;
    if (remaining) {
        count = field_800BCA80;
        voice = field_800BCA7C;
        if (count--) {
            scale = field_800B3D60;
            do {
                if (voice->active && voice->trackIndex == track->index) {
                    if (!track->pitchBend)
                        adjust = 0;
                    else if (track->pitchBend > 0)
                        adjust = voice->subpatch->bendUp * track->pitchBend * scale;
                    else
                        adjust = voice->subpatch->bendDown * track->pitchBend * scale;
                    ratio = wess_pitch_ratio(voice->wave->tuningCents + adjust +
                                          (voice->key - voice->subpatch->key) * 100 -
                                          voice->subpatch->fine);
                    synth_set_voice_rate(field_800A8210, voice->index + field_800BA460, ratio);
                    if (!--remaining) break;
                }
                voice++;
            } while (count--);
        }
    }
}
