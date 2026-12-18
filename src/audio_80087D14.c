#include "audio_voice.h"

void func_80087D14(SequenceTrack *track)
{
    static int i;
    static unsigned char key, velocity, count;
    static VoicePatch *patch;
    static VoiceSubpatch *subpatch;
    static VoiceWave *wave;

    key = track->command[1];
    velocity = track->command[2];
    patch = &field_800BCA8C[track->field4];
    count = patch->count;
    i = 0;
    while (count--) {
        subpatch = &field_800BCA90[patch->first + i];
        wave = &field_800BCA94[subpatch->waveform];
        if (key >= subpatch->low && key <= subpatch->high) {
            func_80087AD8(track, subpatch, wave, key, velocity);
        }
        i++;
    }
}
