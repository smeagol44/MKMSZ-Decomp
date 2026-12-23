#include "sequence.h"
#include "audio_message.h"

void wess_apply_event_stop(int id, int useRamp, int releaseMs)
{
    unsigned char count, active;
    SequenceSlot *slot;
    int remaining, tracks;
    unsigned char *index;
    SequenceTrack *track;
    int previousMs;

    if (wess_has_event(id)) {
        wess_enter_critical();
        count = wess_slot_count_byte;
        active = sequence_state->activeSlots;
        slot = sequence_state->slots;
        if (active) {
            if (useRamp) {
                previousMs = wess_mute_duration();
                wess_set_mute_duration(releaseMs);
            }
            while (count--) {
                if (slot->active) {
                    if (id == slot->sequence && slot->stopPending) {
                        slot->stopPending = 0;
                        tracks = slot->trackCount;
                        remaining = sequence_state->indexCount;
                        index = slot->indices;
                        while (remaining--) {
                            if (*index != WESS_NO_TRACK) {
                                track = sequence_state->tracks + *index;
                                wess_drivers[track->driver]->stopTrack(track);
                                if (!--tracks) break;
                            }
                            index++;
                        }
                    }
                    if (!--active) break;
                }
                slot++;
            }
            if (useRamp) wess_set_mute_duration(previousMs);
        }
        wess_leave_critical();
    }
}
