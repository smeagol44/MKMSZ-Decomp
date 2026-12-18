#include "audio_voice.h"

void func_80087AD8(SequenceTrack *track, VoiceSubpatch *subpatch, VoiceWave *wave,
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
            func_80087614(voice, track, subpatch, wave, key, velocity);
            replace = 0;
            break;
        }
        if (voice->priority <= subpatch->priority) {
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
        func_800876C4(best);
        func_80087614(best, track, subpatch, wave, key, velocity);
    }
}
