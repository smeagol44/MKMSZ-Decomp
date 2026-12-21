#include "sequence.h"
#include "audio_message.h"

extern void wess_begin_note_capture(int);
extern void wess_end_note_capture(void);

void wess_apply_global_pause(int mode, int rememberMask)
{
    int count, active;
    SequenceSlot *slot;
    int remaining, tracks;
    unsigned char *index;
    SequenceTrack *track;

    if (wess_bank_loaded()) {
        wess_enter_critical();
        if (mode == 1) wess_begin_note_capture(rememberMask);
        count = field_800A8014;
        active = sequence_state->activeSlots;
        slot = sequence_state->slots;
        if (active) {
            while (count--) {
                if (slot->active && slot->pausePending) {
                    slot->pausePending = 0;
                    tracks = slot->trackCount;
                    remaining = sequence_state->indexCount;
                    index = slot->indices;
                    while (remaining--) {
                        if (*index != WESS_NO_TRACK) {
                            track = sequence_state->tracks + *index;
                            if (mode == 1) field_800A7FD0[track->driver]->muteVoices(track);
                            wess_pause_track(track, slot);
                            if (!--tracks) break;
                        }
                        index++;
                    }
                    if (!--active) break;
                }
                slot++;
            }
        }
        if (mode == 1) wess_end_note_capture();
        wess_leave_critical();
    }
}
