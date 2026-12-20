#include "audio_voice.h"

void wess_select_voice(SequenceTrack *track, VoiceSubpatch *subpatch, VoiceWave *wave,
                   unsigned char key, unsigned char velocity)
{
    static int count, replace;
    static SequenceVoice *voice, *best;
    static int priority;
    static unsigned time;

    time = -1;
    priority = 256;
    count = field_800BCA80;
    voice = field_800BCA7C;
    best = 0;
    replace = 0;
    while (count--) {
        if (!voice->active) {
            wess_bind_voice(voice, track, subpatch, wave, key, velocity);
            replace = 0;
            break;
        }
        if (voice->priority <= subpatch->priority) {
            /* Release and time can displace a lower-priority candidate.
             * The comparison here is deliberately not limited to ties. */
            if (voice->priority < priority) {
                replace = 1;
                priority = voice->priority;
                time = voice->time;
                best = voice;
            } else if (voice->releasing) {
                if (best->releasing) {
                    if (voice->time < time) {
                        replace = 1;
                        priority = voice->priority;
                        time = voice->time;
                        best = voice;
                    }
                } else {
                    replace = 1;
                    priority = voice->priority;
                    time = voice->time;
                    best = voice;
                }
            } else if (!best->releasing && voice->time < time) {
                replace = 1;
                priority = voice->priority;
                time = voice->time;
                best = voice;
            }
        }
        voice++;
    }
    if (replace) {
        wess_retire_voice(best);
        wess_bind_voice(best, track, subpatch, wave, key, velocity);
    }
}
