#include "audio_events.h"

void wess_sequence_call(SequenceTrack *track)
{
    static short label, count;
    static unsigned target;
    static unsigned char left, *index;
    static SequenceTrack *current;
    static SequenceSlot *slot;

    label = EVENT_SHORT(track->command, 1);
    if (label < 0 || label >= track->labelCount) return;
    slot = track->slotIndex + wess_slots;
    count = wess_driver_state->table->entries[slot->sequence].count;
    left = slot->trackCount;
    index = slot->indices;
    while (count--) {
        if (*index != WESS_NO_TRACK) {
            current = *index + wess_tracks;
            *current->stackTop = (unsigned)(field_800A80A0[WESS_CALL_SEQUENCE] + current->command);
            current->stackTop++;
            target = current->labels[label];
            target += (unsigned)current->stream;
            current->command = (unsigned char *)target;
            current->delta = 0;
            current->skipAdvance = 1;
            if (!--left) break;
        }
        index++;
    }
}
