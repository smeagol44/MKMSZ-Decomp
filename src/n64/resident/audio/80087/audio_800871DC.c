#include "audio_voice.h"

void wess_change_pan(SequenceTrack *track)
{
    static int remaining, count;
    static SequenceVoice *voice;
    static short pan;
    static unsigned char value;

    value = track->command[1];
    if (track->pan == value) return;
    track->pan = value;
    if (field_800A81F4) {
        remaining = track->voiceCount;
        if (remaining) {
            count = wess_voice_count;
            voice = wess_voices;
            while (count--) {
                if (voice->active && voice->trackIndex == track->index) {
                    pan = track->pan + voice->subpatch->pan - 64;
                    if (pan > 127) pan = 127;
                    if (pan < 0) pan = 0;
                    alSynSetPan(alGlobals, &wess_synth_voices[voice->index], pan);
                    if (!--remaining) break;
                }
                voice++;
            }
        }
    }
}
