#include "audio_resume.h"

void func_80086188(SequenceTrack *track, short sequence, short index,
                   unsigned char key, unsigned char velocity, VoiceSubpatch *patch, VoiceWave *wave)
{
    if (field_800A81FC && ((track->kind == 1 && (field_800A81FC->mask & 1)) ||
                          (track->kind == 0 && (field_800A81FC->mask & 2)))) {
        if (field_800A81FC->count < 32) {
            field_800A81FC->entries[field_800A81FC->count].sequence = sequence;
            field_800A81FC->entries[field_800A81FC->count].index = index;
            field_800A81FC->entries[field_800A81FC->count].key = key;
            field_800A81FC->entries[field_800A81FC->count].velocity = velocity;
            field_800A81FC->entries[field_800A81FC->count].patch = patch;
            field_800A81FC->entries[field_800A81FC->count].wave = wave;
            field_800A81FC->count++;
        }
    }
}
