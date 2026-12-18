#include "track_params.h"

SequenceTrack *func_800817C0(int id, int index)
{
    if (id > 0 && (unsigned)id <= (unsigned)field_800A8014) {
        SequenceSlot *slot = sequence_state->slots + (unsigned char)(id - 1);
        if (slot->bit6) {
            int n = slot->indices[index];
            if (n != 0xFF) {
                SequenceTrack *track = n + sequence_state->tracks;
                if (track->bit5) return track;
            }
        }
    }
    return 0;
}
