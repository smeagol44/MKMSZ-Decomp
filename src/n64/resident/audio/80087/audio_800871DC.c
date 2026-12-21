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
            count = field_800BCA80;
            voice = field_800BCA7C;
            while (count--) {
                if (voice->active && voice->trackIndex == track->index) {
                    pan = track->pan + voice->subpatch->pan - 64;
                    if (pan > 127) pan = 127;
                    if (pan < 0) pan = 0;
                    synth_send_control_byte(field_800A8210, &field_800BA460[voice->index], pan);
                    if (!--remaining) break;
                }
                voice++;
            }
        }
    }
}
