#include "audio_voice.h"

void wess_note_on(SequenceTrack *track)
{
    static int i;
    static unsigned char key, velocity, count;
    static VoicePatch *patch;
    static VoiceSubpatch *subpatch;
    static VoiceWave *wave;

    key = track->command[1];
    velocity = track->command[2];
    patch = &field_800BCA8C[track->patch];
    count = patch->count;
    i = 0;
    while (count--) {
        subpatch = &field_800BCA90[patch->first + i];
        wave = &field_800BCA94[subpatch->waveform];
        if (key >= subpatch->low && key <= subpatch->high) {
            wess_select_voice(track, subpatch, wave, key, velocity);
        }
        i++;
    }
}
