#include "audio_voice.h"

void wess_change_control_15(SequenceTrack *track)
{
    static int remaining, count;
    static SequenceVoice *voice;
    static unsigned char value;

    /* Command 15 and pan both emit a type-12 byte on this driver. */
    value = track->command[1];
    if (track->control15 == value) return;
    track->control15 = value;
    remaining = track->voiceCount;
    if (remaining) {
        voice = wess_voices;
        count = wess_voice_count;
        while (count--) {
            if (voice->active && voice->trackIndex == track->index) {
                alSynSetPan(alGlobals, &wess_synth_voices[voice->index], value);
                if (!--remaining) break;
            }
            voice++;
        }
    }
}
