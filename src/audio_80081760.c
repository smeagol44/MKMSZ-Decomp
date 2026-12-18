#include "track_params.h"

SequenceSlot *func_80081760(int id)
{
    if (id > 0 && (unsigned)id <= (unsigned)field_800A8014) {
        SequenceSlot *slot = sequence_state->slots + (unsigned char)(id - 1);
        if (slot->bit6) return slot;
    }
    return 0;
}
