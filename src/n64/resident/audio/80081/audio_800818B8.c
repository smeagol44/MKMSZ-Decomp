#include "track_params.h"

int wess_reserved_slot_status(int handle)
{
    SequenceSlot *slot;
    int result;

    if (!wess_bank_loaded()) return 0;
    result = 0;
    slot = wess_find_reserved_slot(handle);
    if (slot) {
        if (!slot->status) result = 1;
        else if (slot->status == 1) result = 2;
    }
    return result;
}
