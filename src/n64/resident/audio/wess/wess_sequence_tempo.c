#include "audio_events.h"

void wess_sequence_tempo(SequenceTrack *track)
{
    static short count;
    static unsigned char left, *index;
    static SequenceTrack *current;
    static SequenceSlot *slot;

    slot = track->slotIndex + wess_slots;
    count = wess_driver_state->table->entries[slot->sequence].count;
    left = slot->trackCount;
    index = slot->indices;
    while (count--) {
        if (*index != WESS_NO_TRACK) {
            current = *index + wess_tracks;
            current->tempo = EVENT_SHORT(track->command, 1);
            current->step = wess_compute_track_step(wess_tick_rate(),
                current->pulsesPerBeat, current->tempo);
            if (!--left) break;
        }
        index++;
    }
}
