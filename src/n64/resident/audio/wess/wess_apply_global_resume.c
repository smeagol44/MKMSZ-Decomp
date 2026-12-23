#include "sequence.h"
#include "audio_message.h"
extern void wess_replay_captured_notes(short, unsigned char, SequenceTrack *);

void wess_apply_global_resume(int restartVoices)
{
    int count, active;
    SequenceSlot *slot;
    int remaining, tracks;
    unsigned char *index;
    SequenceTrack *track;

    if (wess_bank_loaded()) {
        wess_enter_critical();
        count = wess_slot_count;
        active = sequence_state->activeSlots;
        slot = sequence_state->slots;
        if (active) {
            while (count--) {
                if (slot->active && slot->resumePending) {
                    slot->resumePending = 0;
                    tracks = slot->trackCount;
                    remaining = sequence_state->indexCount;
                    index = slot->indices;
                    while (remaining--) {
                        if (*index != WESS_NO_TRACK) {
                            track = sequence_state->tracks + *index;
                            wess_resume_track(track, slot);
                            if (restartVoices) wess_replay_captured_notes(slot->sequence, *index, track);
                            if (!--tracks) break;
                        }
                        index++;
                    }
                    if (!--active) break;
                }
                slot++;
            }
        }
        wess_leave_critical();
    }
}
