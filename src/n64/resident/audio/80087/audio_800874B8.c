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
        voice = field_800BCA7C;
        count = field_800BCA80;
        while (count--) {
            if (voice->active && voice->trackIndex == track->index) {
                synth_send_control_byte(field_800A8210, &field_800BA460[voice->index], value);
                if (!--remaining) break;
            }
            voice++;
        }
    }
}
