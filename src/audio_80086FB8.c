#include "audio_voice.h"

void wess_change_level(SequenceTrack *track)
{
    static int remaining, count;
    static unsigned volume;
    static SequenceVoice *voice;
    static unsigned char value;

    value = track->command[1];
    if (track->level == value) return;
    track->level = value;
    remaining = track->voiceCount;
    if (remaining) {
        count = field_800BCA80;
        voice = field_800BCA7C;
        while (count--) {
            if (voice->active && voice->trackIndex == track->index) {
                if (track->kind == WESS_SFX) {
                    volume = (unsigned)voice->velocity * voice->subpatch->level *
                             track->level * field_800A81EC >> 13;
                } else {
                    volume = (unsigned)voice->velocity * voice->subpatch->level *
                             track->level * field_800A81F0 >> 13;
                }
                synth_ramp_voice_level(field_800A8210, &field_800BA460[voice->index], (short)volume, 1000);
                if (!--remaining) break;
            }
            voice++;
        }
    }
}
