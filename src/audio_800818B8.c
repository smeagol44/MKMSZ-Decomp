#include "track_params.h"

int func_800818B8(int id)
{
    SequenceSlot *slot;
    int result;

    if (!func_8007DD88()) return 0;
    result = 0;
    slot = func_80081760(id);
    if (slot) {
        if (!slot->status) result = 1;
        else if (slot->status == 1) result = 2;
    }
    return result;
}
