#include "audio_resume.h"

void wess_capture_note(SequenceTrack *track, short sequence, short index,
                   unsigned char key, unsigned char velocity, VoiceSubpatch *patch, VoiceWave *wave)
{
    if (wess_note_capture && ((track->kind == WESS_MUSIC && (wess_note_capture->mask & 1)) ||
                          (track->kind == WESS_SFX && (wess_note_capture->mask & 2)))) {
        if (wess_note_capture->count < 32) {
            wess_note_capture->entries[wess_note_capture->count].sequence = sequence;
            wess_note_capture->entries[wess_note_capture->count].index = index;
            wess_note_capture->entries[wess_note_capture->count].key = key;
            wess_note_capture->entries[wess_note_capture->count].velocity = velocity;
            wess_note_capture->entries[wess_note_capture->count].patch = patch;
            wess_note_capture->entries[wess_note_capture->count].wave = wave;
            wess_note_capture->count++;
        }
    }
}
