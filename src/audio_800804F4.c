#include "sequence.h"
#include "audio_message.h"

void func_800804F4(int mode, int value)
{
    int count, active;
    SequenceSlot *slot;

    if (func_8007DD88()) {
        func_80083C3C();
        count = field_800A8014;
        active = sequence_state->active;
        slot = sequence_state->slots;
        if (active) {
            while (count--) {
                if (slot->active) {
                    slot->bit5 = 1;
                    if (!--active) break;
                }
                slot++;
            }
        }
        func_800845D0(8);
        func_80084628(&mode, 4);
        func_80084628(&value, 4);
        func_80083C7C();
    }
}
