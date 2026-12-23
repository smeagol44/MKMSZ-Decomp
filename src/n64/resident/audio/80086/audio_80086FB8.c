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
        count = wess_voice_count;
        voice = wess_voices;
        while (count--) {
            if (voice->active && voice->trackIndex == track->index) {
                if (track->kind == WESS_SFX) {
                    volume = (unsigned)voice->velocity * voice->subpatch->level *
                             track->level * field_800A81EC >> 13;
                } else {
                    volume = (unsigned)voice->velocity * voice->subpatch->level *
                             track->level * field_800A81F0 >> 13;
                }
                alSynSetVol(alGlobals, &wess_synth_voices[voice->index], (short)volume, 1000);
                if (!--remaining) break;
            }
            voice++;
        }
    }
}
