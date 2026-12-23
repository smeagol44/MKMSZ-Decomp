#include "track_params.h"
#include "audio_message.h"

void wess_apply_tag_update(int tag, TrackParams *params)
{
    unsigned char count, active;
    SequenceSlot *slot;
    int remaining;
    int tracks;
    unsigned char *index;
    SequenceTrack *track;

    if (wess_bank_loaded()) {
        wess_enter_critical();
        count = wess_slot_count_byte;
        active = sequence_state->activeSlots;
        slot = sequence_state->slots;
        if (active) {
            while (count--) {
                if (slot->active) {
                    if (tag == slot->tag) {
                        tracks = slot->trackCount;
                        remaining = sequence_state->indexCount;
                        index = slot->indices;
                        while (remaining--) {
                            if (*index != WESS_NO_TRACK) {
                                track = sequence_state->tracks + *index;
                                if (params) wess_update_track_params(track, params);
                                if (!--tracks) break;
                            }
                            index++;
                        }
                    }
                    if (!--active) break;
                }
                slot++;
            }
        }
        wess_leave_critical();
    }
}
