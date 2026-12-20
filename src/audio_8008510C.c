#include "audio_events.h"

void wess_sequence_tempo(SequenceTrack *track)
{
    static short count;
    static unsigned char left, *index;
    static SequenceTrack *current;
    static SequenceSlot *slot;

    slot = track->slotIndex + field_800A818C;
    count = field_800A8190->table->entries[slot->sequence].count;
    left = slot->trackCount;
    index = slot->indices;
    while (count--) {
        if (*index != WESS_NO_TRACK) {
            current = *index + field_800A8188;
            current->tempo = EVENT_SHORT(track->command, 1);
            current->step = wess_compute_track_step(wess_tick_rate(),
                current->pulsesPerBeat, current->tempo);
            if (!--left) break;
        }
        index++;
    }
}
