#include "track_params.h"

SequenceSlot *wess_find_reserved_slot(int handle)
{
    if (handle > 0 && (unsigned)handle <= (unsigned)wess_slot_count) {
        SequenceSlot *slot = sequence_state->slots + (unsigned char)(handle - 1);
        if (slot->reserved) return slot;
    }
    return 0;
}
