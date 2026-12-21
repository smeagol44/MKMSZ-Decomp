#include "audio_resume.h"

void wess_replay_captured_notes(short sequence, unsigned char index, SequenceTrack *track)
{
    int i;
    for (i = 0; i < field_800BCAF0.count; i++) {
        if (index == field_800BCAF0.entries[i].index &&
            sequence == field_800BCAF0.entries[i].sequence &&
            field_800BCAF0.entries[i].patch) {
            wess_select_voice(track, field_800BCAF0.entries[i].patch,
                          field_800BCAF0.entries[i].wave,
                          field_800BCAF0.entries[i].key,
                          field_800BCAF0.entries[i].velocity);
            field_800BCAF0.entries[i].patch = 0;
        }
    }
}
