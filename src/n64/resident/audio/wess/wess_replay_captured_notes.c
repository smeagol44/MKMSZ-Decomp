#include "audio_resume.h"

void wess_replay_captured_notes(short sequence, unsigned char index, SequenceTrack *track)
{
    int i;
    for (i = 0; i < wess_note_capture_storage.count; i++) {
        if (index == wess_note_capture_storage.entries[i].index &&
            sequence == wess_note_capture_storage.entries[i].sequence &&
            wess_note_capture_storage.entries[i].patch) {
            wess_select_voice(track, wess_note_capture_storage.entries[i].patch,
                          wess_note_capture_storage.entries[i].wave,
                          wess_note_capture_storage.entries[i].key,
                          wess_note_capture_storage.entries[i].velocity);
            wess_note_capture_storage.entries[i].patch = 0;
        }
    }
}
